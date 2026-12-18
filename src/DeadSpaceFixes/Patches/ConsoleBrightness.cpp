#include "common.h"
#include "Utils.h"
#include "Config.h"
#include "Patches/Patches.h"

#include "Shaders/Supersampling.h"

#include <atomic>
#include <cmath>
#include <cstdio>

namespace Features {

	namespace Graphics {

		namespace ConsoleBrightness {

			//Applies the gamma ramp the game hands to SetGammaRamp, which the Xbox 360 build asks for the same way.
			//Exclusive fullscreen passes it to the screen. A window gets no gamma ramp, so there the ramp is drawn
			//over the finished back buffer right before Present. With ConsoleTVGamma above 0 both get the ramp
			//turned first into the light the 360 gave on an HDTV.

			const char* const kTag = "[Features/Graphics/ConsoleBrightness]";

			namespace {

				Reset_t oReset = nullptr;
				Present_t oPresent = nullptr;
				std::atomic<bool> g_Active{ false };

				//SetGammaRamp can come from another thread than Present
				SRWLOCK g_RampLock = SRWLOCK_INIT;
				D3DGAMMARAMP g_GameRamp = {};
				float g_GameExponent = 1.0f;
				LONG g_GameSerial = 0; //0 until the game has handed over a ramp
				bool g_Presenting = false;

				//everything below belongs to the thread that calls Present and Reset
				D3DGAMMARAMP g_Ramp = {};
				float g_Exponent = 1.0f;
				LONG g_Serial = 0;

				enum class DeviceRamp { Unknown, Straight, Game };
				DeviceRamp g_DeviceRamp = DeviceRamp::Unknown;
				LONG g_DeviceSerial = 0;

				enum class Mode { None, Window, Fullscreen };
				Mode g_LoggedMode = Mode::None;
				bool g_PassUnavailable = false;

				IDirect3DDevice9* g_pResourceDevice = nullptr;
				IDirect3DVertexShader9* g_pVertexShader = nullptr;
				IDirect3DPixelShader9* g_pPixelShader = nullptr;
				IDirect3DVertexDeclaration9* g_pDeclaration = nullptr;
				IDirect3DTexture9* g_pRampTexture = nullptr; //256x1, one texel per ramp entry
				LONG g_TextureSerial = 0;
				//default pool, Reset fails while these exist
				IDirect3DTexture9* g_pFrameCopy = nullptr;
				IDirect3DStateBlock9* g_pSavedState = nullptr;
				D3DSURFACE_DESC g_FrameCopyDesc = {};

				const float kTriangle[3][2] = { { -1.0f, -1.0f }, { -1.0f, 3.0f }, { 3.0f, -1.0f } };

				const D3DVERTEXELEMENT9 kVertexElements[] = {
					{ 0, 0, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
					D3DDECL_END()
				};

				//ps_3_0, written out by hand as fxc only runs on Windows: looks each channel of the frame (s0) up in
				//the ramp texture (s1), at the centre of the texel its 8 bit value names
				const DWORD kRampPixelShader[] = {
					0xFFFF0300,
					0x05000051, 0xA00F0000, 0x3F7F0000, 0x3B000000, 0x3F000000, 0x00000000, //def c0, 255/256, 0.5/256, 0.5, 0
					0x0200001F, 0x80000005, 0x90030000,                                     //dcl_texcoord v0.xy
					0x0200001F, 0x90000000, 0xA00F0800,                                     //dcl_2d s0
					0x0200001F, 0x90000000, 0xA00F0801,                                     //dcl_2d s1
					0x03000042, 0x800F0000, 0x90E40000, 0xA0E40800,                         //texld r0, v0, s0
					0x04000004, 0x80070001, 0x80E40000, 0xA0000000, 0xA0550000,             //mad r1.xyz, r0, c0.x, c0.y
					0x02000001, 0x80080001, 0xA0AA0000,                                     //mov r1.w, c0.z
					0x03000042, 0x800F0002, 0x80EC0001, 0xA0E40801,                         //texld r2, r1.xwzw, s1
					0x03000042, 0x800F0003, 0x80ED0001, 0xA0E40801,                         //texld r3, r1.ywzw, s1
					0x03000042, 0x800F0004, 0x80EE0001, 0xA0E40801,                         //texld r4, r1.zwzw, s1
					0x02000001, 0x80010000, 0x80000002,                                     //mov r0.x, r2.x
					0x02000001, 0x80020000, 0x80550003,                                     //mov r0.y, r3.y
					0x02000001, 0x80040000, 0x80AA0004,                                     //mov r0.z, r4.z
					0x02000001, 0x800F0800, 0x80E40000,                                     //mov oC0, r0
					0x0000FFFF
				};

				//The 360's own SetGammaRamp (0x823e7b70) decodes the game's ramp as sRGB and encodes it again for the display
				//type VdGetCurrentDisplayGamma reports (0x823fabf0), BT.709 for an HDTV, which then shows it at its own gamma.
				//This turns that light back into sRGB for a monitor.
				float ToConsoleTV(float value, float tvGamma)
				{
					float light = value <= 0.04045f ? value / 12.92f : powf((value + 0.055f) / 1.055f, 2.4f);
					float signal = light < 0.018f ? 4.5f * light : 1.099f * powf(light, 0.45f) - 0.099f;
					light = powf(signal, tvGamma);
					float out = light <= 0.0031308f ? 12.92f * light : 1.055f * powf(light, 1.0f / 2.4f) - 0.055f;
					return out < 0.0f ? 0.0f : (out > 1.0f ? 1.0f : out);
				}

				void ToConsoleTV(WORD (&channel)[256], float tvGamma)
				{
					for (WORD& entry : channel)
						entry = static_cast<WORD>(ToConsoleTV(entry / 65535.0f, tvGamma) * 65535.0f + 0.5f);
				}

				//the curve as the log names it, called from the thread that calls Present
				const char* DescribeCurve()
				{
					static char text[64];
					float tvGamma = Config::Features::ConsoleTVGamma;
					if (tvGamma > 0.0f)
						snprintf(text, sizeof(text), "exponent %.3f, for a TV of gamma %.2f", g_Exponent, tvGamma);
					else
						snprintf(text, sizeof(text), "exponent %.3f, with no TV gamma", g_Exponent);
					return text;
				}

				const char* DescribePoints()
				{
					static char text[96];
					snprintf(text, sizeof(text), "0.2, 0.4, 0.6 and 0.8 become %.3f, %.3f, %.3f and %.3f", g_Ramp.green[51] / 65535.0f,
						g_Ramp.green[102] / 65535.0f, g_Ramp.green[153] / 65535.0f, g_Ramp.green[204] / 65535.0f);
					return text;
				}

				template <typename T>
				void SafeRelease(T*& pObject)
				{
					if (pObject)
						pObject->Release();
					pObject = nullptr;
				}

				void ReleaseResetResources()
				{
					SafeRelease(g_pFrameCopy);
					SafeRelease(g_pSavedState);
				}

				void ReleaseResources()
				{
					ReleaseResetResources();
					SafeRelease(g_pVertexShader);
					SafeRelease(g_pPixelShader);
					SafeRelease(g_pDeclaration);
					SafeRelease(g_pRampTexture);
					g_pResourceDevice = nullptr;
				}

				void GiveUpOnPass(const char* pStep, HRESULT hr)
				{
					LOG_WARN(kTag, "Couldn't %s (0x%08X), so a window gets no brightness curve", pStep, static_cast<unsigned int>(hr));
					ReleaseResources();
					g_PassUnavailable = true;
				}

				bool CreateResources(IDirect3DDevice9* pDevice, const D3DSURFACE_DESC& backBuffer)
				{
					if (g_pResourceDevice != pDevice)
						ReleaseResources();

					HRESULT hr = D3D_OK;
					if (!g_pResourceDevice)
					{
						if (FAILED(hr = pDevice->CreateVertexShader(reinterpret_cast<const DWORD*>(g_SupersamplingVS), &g_pVertexShader))
							|| FAILED(hr = pDevice->CreateVertexDeclaration(kVertexElements, &g_pDeclaration))
							|| FAILED(hr = pDevice->CreatePixelShader(kRampPixelShader, &g_pPixelShader))
							|| FAILED(hr = pDevice->CreateTexture(256, 1, 1, 0, D3DFMT_X8R8G8B8, D3DPOOL_MANAGED, &g_pRampTexture, nullptr)))
						{
							GiveUpOnPass("create the shaders and the ramp texture", hr);
							return false;
						}
						g_pResourceDevice = pDevice;
						g_TextureSerial = 0;
					}

					if (g_pFrameCopy && (g_FrameCopyDesc.Width != backBuffer.Width || g_FrameCopyDesc.Height != backBuffer.Height
						|| g_FrameCopyDesc.Format != backBuffer.Format))
						ReleaseResetResources();

					if (!g_pFrameCopy)
					{
						if (FAILED(hr = pDevice->CreateTexture(backBuffer.Width, backBuffer.Height, 1, D3DUSAGE_RENDERTARGET, backBuffer.Format,
								D3DPOOL_DEFAULT, &g_pFrameCopy, nullptr))
							|| FAILED(hr = pDevice->CreateStateBlock(D3DSBT_ALL, &g_pSavedState)))
						{
							GiveUpOnPass("create the copy of the frame", hr);
							return false;
						}
						g_FrameCopyDesc = backBuffer;
					}
					return true;
				}

				bool UpdateRampTexture()
				{
					if (g_TextureSerial == g_Serial)
						return true;

					D3DLOCKED_RECT locked = {};
					HRESULT hr = g_pRampTexture->LockRect(0, &locked, nullptr, 0);
					if (FAILED(hr))
					{
						GiveUpOnPass("fill the ramp texture", hr);
						return false;
					}

					//the back buffer holds 8 bits a channel
					DWORD* pTexels = static_cast<DWORD*>(locked.pBits);
					for (int i = 0; i < 256; i++)
					{
						DWORD red = (g_Ramp.red[i] + 128) / 257;
						DWORD green = (g_Ramp.green[i] + 128) / 257;
						DWORD blue = (g_Ramp.blue[i] + 128) / 257;
						pTexels[i] = 0xFF000000 | (red << 16) | (green << 8) | blue;
					}
					g_pRampTexture->UnlockRect(0);
					g_TextureSerial = g_Serial;
					return true;
				}

				void SetPassState(IDirect3DDevice9* pDevice, const D3DSURFACE_DESC& dest)
				{
					D3DVIEWPORT9 viewport = { 0, 0, dest.Width, dest.Height, 0.0f, 1.0f };
					pDevice->SetViewport(&viewport);

					pDevice->SetVertexDeclaration(g_pDeclaration);
					pDevice->SetVertexShader(g_pVertexShader);
					pDevice->SetPixelShader(g_pPixelShader);
					const float pixelOffset[4] = { -1.0f / dest.Width, 1.0f / dest.Height, 0.0f, 0.0f };
					pDevice->SetVertexShaderConstantF(0, pixelOffset, 1);

					pDevice->SetTexture(0, g_pFrameCopy);
					pDevice->SetTexture(1, g_pRampTexture);
					for (DWORD sampler = 0; sampler < 2; sampler++)
					{
						pDevice->SetSamplerState(sampler, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
						pDevice->SetSamplerState(sampler, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
						pDevice->SetSamplerState(sampler, D3DSAMP_MINFILTER, D3DTEXF_POINT);
						pDevice->SetSamplerState(sampler, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
						pDevice->SetSamplerState(sampler, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
						pDevice->SetSamplerState(sampler, D3DSAMP_MAXMIPLEVEL, 0);
						pDevice->SetSamplerState(sampler, D3DSAMP_SRGBTEXTURE, FALSE);
					}

					pDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
					pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
					pDevice->SetRenderState(D3DRS_STENCILENABLE, FALSE);
					pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
					pDevice->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
					pDevice->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
					pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
					pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
					pDevice->SetRenderState(D3DRS_CLIPPLANEENABLE, 0);
					pDevice->SetRenderState(D3DRS_COLORWRITEENABLE, 0xF);
					pDevice->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
				}

				//the game copies its frame into the back buffer before each Present (sub_7C0E80), so no frame gets the ramp twice
				bool DrawRamp(IDirect3DDevice9* pDevice, IDirect3DSwapChain9* pSwapChain)
				{
					IDirect3DSurface9* pBackBuffer = nullptr;
					D3DSURFACE_DESC backBuffer = {};
					HRESULT hr = pSwapChain->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &pBackBuffer);
					if (SUCCEEDED(hr))
						hr = pBackBuffer->GetDesc(&backBuffer);
					if (FAILED(hr))
					{
						SafeRelease(pBackBuffer);
						GiveUpOnPass("get the back buffer", hr);
						return false;
					}

					if (!CreateResources(pDevice, backBuffer) || !UpdateRampTexture())
					{
						pBackBuffer->Release();
						return false;
					}

					IDirect3DSurface9* pCopy = nullptr;
					if (SUCCEEDED(hr = g_pFrameCopy->GetSurfaceLevel(0, &pCopy)))
						hr = pDevice->StretchRect(pBackBuffer, nullptr, pCopy, nullptr, D3DTEXF_NONE);
					SafeRelease(pCopy);
					if (SUCCEEDED(hr))
						hr = g_pSavedState->Capture();

					if (SUCCEEDED(hr))
					{
						//render targets and the depth buffer aren't part of state blocks
						IDirect3DSurface9* pSavedTargets[4] = {};
						for (DWORD i = 0; i < 4; i++)
							pDevice->GetRenderTarget(i, &pSavedTargets[i]);
						IDirect3DSurface9* pSavedDepth = nullptr;
						pDevice->GetDepthStencilSurface(&pSavedDepth);

						pDevice->SetRenderTarget(0, pBackBuffer);
						for (DWORD i = 1; i < 4; i++)
						{
							if (pSavedTargets[i])
								pDevice->SetRenderTarget(i, nullptr);
						}
						pDevice->SetDepthStencilSurface(nullptr);

						SetPassState(pDevice, backBuffer);
						//the game has ended its scene by now, if it ever hasn't, BeginScene fails and the pass uses the game's
						bool ownScene = SUCCEEDED(pDevice->BeginScene());
						hr = pDevice->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, kTriangle, sizeof(kTriangle[0]));
						if (ownScene)
							pDevice->EndScene();

						for (DWORD i = 0; i < 4; i++)
						{
							if (pSavedTargets[i])
							{
								pDevice->SetRenderTarget(i, pSavedTargets[i]);
								pSavedTargets[i]->Release();
							}
						}
						if (pSavedDepth)
						{
							pDevice->SetDepthStencilSurface(pSavedDepth);
							pSavedDepth->Release();
						}
						g_pSavedState->Apply();
					}
					pBackBuffer->Release();

					if (FAILED(hr))
					{
						if (hr != D3DERR_DEVICELOST)
							GiveUpOnPass("draw the brightness curve", hr);
						return false;
					}

					if (g_LoggedMode != Mode::Window)
					{
						LOG_INFO(kTag, "Drawing the game's brightness curve, %s, over the %ux%u window: %s", DescribeCurve(), backBuffer.Width,
							backBuffer.Height, DescribePoints());
						g_LoggedMode = Mode::Window;
					}
					return true;
				}

				//a ramp drawn over the frame must not reach the screen a second time, where a window does get one
				void SetDeviceRamp(IDirect3DDevice9* pDevice, bool straight, bool windowed)
				{
					if (straight ? g_DeviceRamp == DeviceRamp::Straight : (g_DeviceRamp == DeviceRamp::Game && g_DeviceSerial == g_Serial))
						return;

					if (straight)
					{
						D3DGAMMARAMP ramp;
						for (int i = 0; i < 256; i++)
							ramp.red[i] = ramp.green[i] = ramp.blue[i] = static_cast<WORD>(i * 257);
						Fixes::Graphics::FixFullscreenBrightness::SetDeviceRamp(pDevice, ramp);
						g_DeviceRamp = DeviceRamp::Straight;
						return;
					}

					Fixes::Graphics::FixFullscreenBrightness::SetDeviceRamp(pDevice, g_Ramp);
					g_DeviceRamp = DeviceRamp::Game;
					g_DeviceSerial = g_Serial;

					if (!windowed && g_LoggedMode != Mode::Fullscreen)
					{
						LOG_INFO(kTag, "Exclusive fullscreen, handed the game's brightness curve, %s, to Direct3D for the screen: %s", DescribeCurve(),
							DescribePoints());
						g_LoggedMode = Mode::Fullscreen;
					}
				}

				HRESULT APIENTRY hkReset(IDirect3DDevice9* pDevice, D3DPRESENT_PARAMETERS* pParams)
				{
					if (pDevice == g_pResourceDevice)
						ReleaseResetResources();
					g_DeviceRamp = DeviceRamp::Unknown;
					g_LoggedMode = Mode::None;
					return oReset(pDevice, pParams);
				}

				HRESULT APIENTRY hkPresent(LPDIRECT3DDEVICE9 pDevice, const RECT* pSourceRect, const RECT* pDestRect, HWND hDestWindowOverride, const RGNDATA* pDirtyRegion)
				{
					BeforePresent(pDevice);
					return oPresent(pDevice, pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion);
				}

				bool Hook(void* pTarget, void* pDetour, void** ppOriginal)
				{
					return MH_CreateHook(pTarget, pDetour, ppOriginal) == MH_OK && MH_EnableHook(pTarget) == MH_OK;
				}

				//The game leaves Brightness out of its two Options menus, the main menu's and the pause menu's,
				//unless it runs in exclusive fullscreen.
				void ShowBrightnessMenuInWindow()
				{
					//cmp byte ptr [fullscreen], 0, then a je to the call that opens the menu without Brightness
					const char* sig = "80 3D ? ? ? ? 00 74 04 6A 00 EB 13 8D 14 24 C7 04 24 ? ? ? ? C7 44 24 04 00 00 00 00 52 51 50 BA";
					const BYTE nops[] = { 0x90, 0x90 };

					HMODULE hExe = GetModuleHandleA(nullptr);
					uintptr_t from = reinterpret_cast<uintptr_t>(hExe);
					int patched = 0;
					while (uintptr_t match = Utils::FindPattern(hExe, sig, from, UINTPTR_MAX))
					{
						if (Utils::WriteBytes(match + 7, nops, sizeof(nops)))
							patched++;
						from = match + 1;
					}

					if (patched == 2)
						LOG_INFO(kTag, "Added Brightness to the Options menus in a window too");
					else
						LOG_WARN(kTag, "Changed %d of the 2 Options menus, so Brightness may only show in exclusive fullscreen", patched);
				}
			}

			//true when the ramp is this feature's to apply, false when the caller should pass it on
			bool TakeGameRamp(IDirect3DDevice9* pDevice, const D3DGAMMARAMP& ramp, float exponent)
			{
				if (!g_Active)
					return false;

				D3DGAMMARAMP curve = ramp;
				if (Config::Features::ConsoleTVGamma > 0.0f)
				{
					ToConsoleTV(curve.red, Config::Features::ConsoleTVGamma);
					ToConsoleTV(curve.green, Config::Features::ConsoleTVGamma);
					ToConsoleTV(curve.blue, Config::Features::ConsoleTVGamma);
				}

				AcquireSRWLockExclusive(&g_RampLock);
				g_GameRamp = curve;
				g_GameExponent = exponent;
				g_GameSerial++;
				//until the first Present comes through the hook, the screen gets the curve straight from here
				if (!g_Presenting)
					Fixes::Graphics::FixFullscreenBrightness::SetDeviceRamp(pDevice, curve);
				ReleaseSRWLockExclusive(&g_RampLock);
				return true;
			}

			void BeforePresent(IDirect3DDevice9* pDevice)
			{
				if (!g_Active)
					return;

				AcquireSRWLockExclusive(&g_RampLock);
				g_Presenting = true;
				if (g_Serial != g_GameSerial)
				{
					g_Ramp = g_GameRamp;
					g_Exponent = g_GameExponent;
					g_Serial = g_GameSerial;
				}
				ReleaseSRWLockExclusive(&g_RampLock);

				if (!g_Serial || pDevice->TestCooperativeLevel() != D3D_OK)
					return;

				IDirect3DSwapChain9* pSwapChain = nullptr;
				D3DPRESENT_PARAMETERS params = {};
				if (FAILED(pDevice->GetSwapChain(0, &pSwapChain)))
					return;
				if (SUCCEEDED(pSwapChain->GetPresentParameters(&params)))
				{
					bool windowed = params.Windowed != FALSE;
					bool drawn = windowed && !g_PassUnavailable && DrawRamp(pDevice, pSwapChain);
					SetDeviceRamp(pDevice, drawn, windowed);
				}
				pSwapChain->Release();
			}

			//hookPresent is false when the frame rate cap hooks Present and calls BeforePresent from there, MinHook takes one hook a function
			void Apply(IDirect3DDevice9* pDummyDevice, bool hookPresent)
			{
				if (!Config::Features::ConsoleBrightness)
				{
					LOG_INFO(kTag, "Kept the mod's brightness: no curve in a window, a rescaled one in exclusive fullscreen");
					return;
				}

				void** pVTable = *reinterpret_cast<void***>(pDummyDevice);

				if (!Hook(pVTable[16], reinterpret_cast<void*>(&hkReset), reinterpret_cast<void**>(&oReset)))
				{
					LOG_WARN(kTag, "Couldn't hook Reset, so only exclusive fullscreen gets the game's brightness curve");
					return;
				}

				if (hookPresent && !Hook(pVTable[17], reinterpret_cast<void*>(&hkPresent), reinterpret_cast<void**>(&oPresent)))
				{
					LOG_WARN(kTag, "Couldn't hook Present, so only exclusive fullscreen gets the game's brightness curve");
					return;
				}

				g_Active = true;
				LOG_INFO(kTag, "Hooked Reset%s for the game's own brightness curve, as on the Xbox 360", hookPresent ? " and Present" : "");
				ShowBrightnessMenuInWindow();
			}
		}
	}
}
