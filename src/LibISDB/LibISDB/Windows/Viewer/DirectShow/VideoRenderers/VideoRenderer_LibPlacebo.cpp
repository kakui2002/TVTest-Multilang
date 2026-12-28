/*
  LibISDB
  Copyright(c) 2017-2020 DBCTRADO

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/

/**
 @file   VideoRenderer_LibPlacebo.cpp
 @brief  libplacebo 映像レンダラ
*/


#include "../../../../LibISDBPrivate.hpp"
#include "../../../../LibISDBWindows.hpp"
#include "VideoRenderer_LibPlacebo.hpp"
#include "../DirectShowBase.hpp"
#include "../DirectShowUtilities.hpp"
#include "../../../../Base/DebugDef.hpp"

#include <d3d11.h>
#include <dxgi.h>
#include <dvdmedia.h>
#include <mutex>
#include <vector>

#define PL_STATIC
#define VK_USE_PLATFORM_WIN32_KHR
#include <libplacebo/d3d11.h>
#include <libplacebo/vulkan.h>
#include <libplacebo/renderer.h>
#include <libplacebo/log.h>
#include <libplacebo/utils/upload.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")


namespace LibISDB::DirectShow
{

namespace
{

// {6E2C1A40-7B3D-4F91-9C2A-1B8E4D70A215}
const CLSID CLSID_LibPlaceboRenderer =
	{0x6E2C1A40, 0x7B3D, 0x4F91, {0x9C, 0x2A, 0x1B, 0x8E, 0x4D, 0x70, 0xA2, 0x15}};

const LPCTSTR LIBPLACEBO_WINDOW_CLASS = TEXT("LibISDB libplacebo Video Window");

const GUID MEDIASUBTYPE_NV12_LOCAL =
	{0x3231564E, 0x0000, 0x0010, {0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71}};
const GUID MEDIASUBTYPE_YV12_LOCAL =
	{0x32315659, 0x0000, 0x0010, {0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71}};
const GUID MEDIASUBTYPE_I420_LOCAL =
	{0x30323449, 0x0000, 0x0010, {0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71}};
const GUID MEDIASUBTYPE_IYUV_LOCAL =
	{0x56555949, 0x0000, 0x0010, {0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71}};

enum class FrameFormat {
	Unknown,
	NV12,
	YV12,
	I420,
	YUY2,
	RGB32,
};

struct PlaceboApi {
	HMODULE Module = nullptr;
	pl_log (*log_create)(int, const struct pl_log_params *) = nullptr;
	void (*log_destroy)(pl_log *) = nullptr;
	pl_d3d11 (*d3d11_create)(pl_log, const struct pl_d3d11_params *) = nullptr;
	void (*d3d11_destroy)(pl_d3d11 *) = nullptr;
	pl_swapchain (*d3d11_create_swapchain)(pl_d3d11, const struct pl_d3d11_swapchain_params *) = nullptr;
	pl_vulkan (*vulkan_create)(pl_log, const struct pl_vulkan_params *) = nullptr;
	void (*vulkan_destroy)(pl_vulkan *) = nullptr;
	pl_swapchain (*vulkan_create_swapchain)(pl_vulkan, const struct pl_vulkan_swapchain_params *) = nullptr;
	void (*swapchain_destroy)(pl_swapchain *) = nullptr;
	bool (*swapchain_resize)(pl_swapchain, int *, int *) = nullptr;
	bool (*swapchain_start_frame)(pl_swapchain, struct pl_swapchain_frame *) = nullptr;
	bool (*swapchain_submit_frame)(pl_swapchain) = nullptr;
	void (*swapchain_swap_buffers)(pl_swapchain) = nullptr;
	pl_renderer (*renderer_create)(pl_log, pl_gpu) = nullptr;
	void (*renderer_destroy)(pl_renderer *) = nullptr;
	bool (*render_image)(pl_renderer, const struct pl_frame *, const struct pl_frame *, const struct pl_render_params *) = nullptr;
	void (*frame_from_swapchain)(struct pl_frame *, const struct pl_swapchain_frame *) = nullptr;
	bool (*upload_plane)(pl_gpu, struct pl_plane *, pl_tex *, const struct pl_plane_data *) = nullptr;
	void (*tex_destroy)(pl_gpu, pl_tex *) = nullptr;
	const struct pl_render_params *render_default_params = nullptr;
};

PlaceboApi g_Api;
std::once_flag g_ApiOnce;
bool g_ApiLoaded = false;

FARPROC RequireProc(HMODULE Module, const char *Name)
{
	return ::GetProcAddress(Module, Name);
}

std::wstring FindPlaceboDll()
{
	WCHAR ExePath[MAX_PATH];
	const DWORD Length = ::GetModuleFileNameW(nullptr, ExePath, MAX_PATH);
	if (Length == 0 || Length >= MAX_PATH)
		return std::wstring();

	std::wstring Dir(ExePath, Length);
	const size_t Slash = Dir.find_last_of(L"\\/");
	if (Slash == std::wstring::npos)
		return std::wstring();
	Dir.resize(Slash);

	const std::wstring Folder = Dir + L"\\Codecs\\libplacebo";
	WIN32_FIND_DATAW Find;
	const HANDLE Handle = ::FindFirstFileW((Folder + L"\\libplacebo-*.dll").c_str(), &Find);
	if (Handle == INVALID_HANDLE_VALUE)
		return std::wstring();
	::FindClose(Handle);
	return Folder + L"\\" + Find.cFileName;
}

bool LoadPlaceboApi()
{
	std::call_once(g_ApiOnce, []() {
		const std::wstring Path = FindPlaceboDll();
		if (Path.empty())
			return;

		HMODULE Module = ::LoadLibraryExW(Path.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
		if (Module == nullptr)
			return;

		PlaceboApi Api;
		Api.Module = Module;
		Api.log_create = reinterpret_cast<decltype(Api.log_create)>(RequireProc(Module, "pl_log_create_387"));
		Api.log_destroy = reinterpret_cast<decltype(Api.log_destroy)>(RequireProc(Module, "pl_log_destroy"));
		Api.d3d11_create = reinterpret_cast<decltype(Api.d3d11_create)>(RequireProc(Module, "pl_d3d11_create"));
		Api.d3d11_destroy = reinterpret_cast<decltype(Api.d3d11_destroy)>(RequireProc(Module, "pl_d3d11_destroy"));
		Api.d3d11_create_swapchain = reinterpret_cast<decltype(Api.d3d11_create_swapchain)>(RequireProc(Module, "pl_d3d11_create_swapchain"));
		Api.vulkan_create = reinterpret_cast<decltype(Api.vulkan_create)>(RequireProc(Module, "pl_vulkan_create"));
		Api.vulkan_destroy = reinterpret_cast<decltype(Api.vulkan_destroy)>(RequireProc(Module, "pl_vulkan_destroy"));
		Api.vulkan_create_swapchain = reinterpret_cast<decltype(Api.vulkan_create_swapchain)>(RequireProc(Module, "pl_vulkan_create_swapchain"));
		Api.swapchain_destroy = reinterpret_cast<decltype(Api.swapchain_destroy)>(RequireProc(Module, "pl_swapchain_destroy"));
		Api.swapchain_resize = reinterpret_cast<decltype(Api.swapchain_resize)>(RequireProc(Module, "pl_swapchain_resize"));
		Api.swapchain_start_frame = reinterpret_cast<decltype(Api.swapchain_start_frame)>(RequireProc(Module, "pl_swapchain_start_frame"));
		Api.swapchain_submit_frame = reinterpret_cast<decltype(Api.swapchain_submit_frame)>(RequireProc(Module, "pl_swapchain_submit_frame"));
		Api.swapchain_swap_buffers = reinterpret_cast<decltype(Api.swapchain_swap_buffers)>(RequireProc(Module, "pl_swapchain_swap_buffers"));
		Api.renderer_create = reinterpret_cast<decltype(Api.renderer_create)>(RequireProc(Module, "pl_renderer_create"));
		Api.renderer_destroy = reinterpret_cast<decltype(Api.renderer_destroy)>(RequireProc(Module, "pl_renderer_destroy"));
		Api.render_image = reinterpret_cast<decltype(Api.render_image)>(RequireProc(Module, "pl_render_image"));
		Api.frame_from_swapchain = reinterpret_cast<decltype(Api.frame_from_swapchain)>(RequireProc(Module, "pl_frame_from_swapchain"));
		Api.upload_plane = reinterpret_cast<decltype(Api.upload_plane)>(RequireProc(Module, "pl_upload_plane"));
		Api.tex_destroy = reinterpret_cast<decltype(Api.tex_destroy)>(RequireProc(Module, "pl_tex_destroy"));
		Api.render_default_params = reinterpret_cast<const struct pl_render_params *>(RequireProc(Module, "pl_render_default_params"));

		if (!Api.log_create || !Api.log_destroy || !Api.d3d11_create || !Api.d3d11_destroy
				|| !Api.d3d11_create_swapchain || !Api.swapchain_destroy || !Api.swapchain_resize
				|| !Api.swapchain_start_frame || !Api.swapchain_submit_frame || !Api.swapchain_swap_buffers
				|| !Api.renderer_create || !Api.renderer_destroy || !Api.render_image
				|| !Api.frame_from_swapchain || !Api.upload_plane || !Api.tex_destroy
				|| !Api.render_default_params) {
			::FreeLibrary(Module);
			return;
		}

		g_Api = Api;
		g_ApiLoaded = true;
	});

	return g_ApiLoaded;
}

FrameFormat FormatFromSubtype(const GUID &Subtype)
{
	if (Subtype == MEDIASUBTYPE_NV12_LOCAL)
		return FrameFormat::NV12;
	if (Subtype == MEDIASUBTYPE_YV12_LOCAL)
		return FrameFormat::YV12;
	if (Subtype == MEDIASUBTYPE_I420_LOCAL || Subtype == MEDIASUBTYPE_IYUV_LOCAL)
		return FrameFormat::I420;
	if (Subtype == MEDIASUBTYPE_YUY2)
		return FrameFormat::YUY2;
	if (Subtype == MEDIASUBTYPE_RGB32)
		return FrameFormat::RGB32;
	return FrameFormat::Unknown;
}

bool ReadVideoInfo(const AM_MEDIA_TYPE *pmt, int *pWidth, int *pHeight, FrameFormat *pFormat, bool *pBottomUp)
{
	if (pmt == nullptr || pmt->pbFormat == nullptr)
		return false;
	if (pmt->majortype != MEDIATYPE_Video)
		return false;

	const FrameFormat Format = FormatFromSubtype(pmt->subtype);
	if (Format == FrameFormat::Unknown)
		return false;

	const BITMAPINFOHEADER *pbmi = nullptr;
	if (pmt->formattype == FORMAT_VideoInfo && pmt->cbFormat >= sizeof(VIDEOINFOHEADER)) {
		pbmi = &reinterpret_cast<const VIDEOINFOHEADER *>(pmt->pbFormat)->bmiHeader;
	} else if (pmt->formattype == FORMAT_VideoInfo2 && pmt->cbFormat >= sizeof(VIDEOINFOHEADER2)) {
		pbmi = &reinterpret_cast<const VIDEOINFOHEADER2 *>(pmt->pbFormat)->bmiHeader;
	} else {
		return false;
	}

	const int Width = pbmi->biWidth;
	const int Height = std::abs(pbmi->biHeight);
	if (Width <= 0 || Height <= 0)
		return false;

	*pWidth = Width;
	*pHeight = Height;
	*pFormat = Format;
	*pBottomUp = (Format == FrameFormat::RGB32) && (pbmi->biHeight > 0);
	return true;
}

int PackedStride(FrameFormat Format, int Width, int Height, long SampleSize)
{
	if (Height <= 0)
		return Width;

	switch (Format) {
	case FrameFormat::NV12:
	case FrameFormat::YV12:
	case FrameFormat::I420:
		if (SampleSize > 0) {
			const long Plane = SampleSize * 2 / (Height * 3);
			if (Plane >= Width)
				return static_cast<int>(Plane);
		}
		return Width;

	case FrameFormat::YUY2:
		if (SampleSize >= Width * Height * 2)
			return static_cast<int>(SampleSize / Height);
		return Width * 2;

	case FrameFormat::RGB32:
		if (SampleSize >= Width * Height * 4)
			return static_cast<int>(SampleSize / Height);
		return ((Width * 32 + 31) / 32) * 4;

	default:
		return Width;
	}
}

} // namespace


class VideoRenderer_LibPlacebo::Presenter
{
public:
	Presenter() = default;
	~Presenter() { Close(); }

	bool Open(HWND hwnd);
	void Close();
	bool SetFormat(int Width, int Height, FrameFormat Format, bool BottomUp);
	bool DrawSample(const BYTE *pData, long Size);
	bool Repaint();
	void SetCrop(const RECT &SourceRect, const RECT &DestRect);
	COMMemoryPointer<> CopyCurrentImage();
	HWND GetWindow() const noexcept { return m_hwnd; }
	void SetWindow(HWND hwnd) noexcept { m_hwnd = hwnd; }

private:
	bool CreateDevice();
	bool CreateD3D11();
	bool CreateVulkan();
	void DestroyDevice();
	bool EnsureSwapchain();
	bool UploadFrame(const BYTE *pData, long Size);
	bool PresentLocked();
	void ReleasePlanes();

	HWND m_hwnd = nullptr;
	pl_log m_Log = nullptr;
	pl_d3d11 m_D3D11 = nullptr;
	pl_vulkan m_Vulkan = nullptr;
	HMODULE m_VulkanModule = nullptr;
	VkInstance m_VkInstance = VK_NULL_HANDLE;
	VkSurfaceKHR m_VkSurface = VK_NULL_HANDLE;
	pl_gpu m_Gpu = nullptr;
	pl_swapchain m_Swapchain = nullptr;
	pl_renderer m_Renderer = nullptr;
	pl_tex m_Textures[4] {};
	std::mutex m_Lock;
	int m_Width = 0;
	int m_Height = 0;
	FrameFormat m_Format = FrameFormat::Unknown;
	bool m_BottomUp = false;
	RECT m_SourceRect {};
	RECT m_DestRect {};
	std::vector<BYTE> m_LastFrame;
	long m_LastSize = 0;
	int m_SwapWidth = 0;
	int m_SwapHeight = 0;
};

class LibPlaceboRendererFilter
	: public CBaseRenderer
{
public:
	LibPlaceboRendererFilter(VideoRenderer_LibPlacebo::Presenter *pPresenter, HRESULT *phr)
		: CBaseRenderer(CLSID_LibPlaceboRenderer, TEXT("libplacebo"), nullptr, phr)
		, m_pPresenter(pPresenter)
	{
	}

	HRESULT CheckMediaType(const CMediaType *pmt) override
	{
		int Width = 0, Height = 0;
		FrameFormat Format = FrameFormat::Unknown;
		bool BottomUp = false;
		if (!ReadVideoInfo(pmt, &Width, &Height, &Format, &BottomUp))
			return E_FAIL;
		return S_OK;
	}

	HRESULT SetMediaType(const CMediaType *pmt) override
	{
		int Width = 0, Height = 0;
		FrameFormat Format = FrameFormat::Unknown;
		bool BottomUp = false;
		if (!ReadVideoInfo(pmt, &Width, &Height, &Format, &BottomUp))
			return E_FAIL;
		if (!m_pPresenter->SetFormat(Width, Height, Format, BottomUp))
			return E_FAIL;
		return CBaseRenderer::SetMediaType(pmt);
	}

	HRESULT DoRenderSample(IMediaSample *pMediaSample) override
	{
		if (pMediaSample == nullptr)
			return E_POINTER;

		AM_MEDIA_TYPE *pmt = nullptr;
		if (SUCCEEDED(pMediaSample->GetMediaType(&pmt)) && pmt != nullptr) {
			SetMediaType(reinterpret_cast<CMediaType *>(pmt));
			DeleteMediaType(pmt);
		}

		BYTE *pBuffer = nullptr;
		if (FAILED(pMediaSample->GetPointer(&pBuffer)) || pBuffer == nullptr)
			return E_FAIL;
		if (!m_pPresenter->DrawSample(pBuffer, pMediaSample->GetActualDataLength()))
			return E_FAIL;
		return S_OK;
	}

private:
	VideoRenderer_LibPlacebo::Presenter *m_pPresenter;
};


bool VideoRenderer_LibPlacebo::Presenter::Open(HWND hwnd)
{
	if (!LoadPlaceboApi())
		return false;

	m_hwnd = hwnd;
	struct pl_log_params LogParams = {};
	LogParams.log_level = PL_LOG_ERR;
	m_Log = g_Api.log_create(387, &LogParams);
	if (!CreateDevice())
		return false;
	if (!EnsureSwapchain())
		return false;
	m_Renderer = g_Api.renderer_create(m_Log, m_Gpu);
	return m_Renderer != nullptr;
}

void VideoRenderer_LibPlacebo::Presenter::Close()
{
	std::lock_guard<std::mutex> Lock(m_Lock);
	DestroyDevice();
	m_hwnd = nullptr;
}

bool VideoRenderer_LibPlacebo::Presenter::CreateDevice()
{
	if (CreateD3D11())
		return true;
	return CreateVulkan();
}

bool VideoRenderer_LibPlacebo::Presenter::CreateD3D11()
{
	struct pl_d3d11_params Params = {};
	Params.allow_software = true;
	Params.min_feature_level = D3D_FEATURE_LEVEL_10_0;
	m_D3D11 = g_Api.d3d11_create(m_Log, &Params);
	if (m_D3D11 == nullptr)
		return false;
	m_Gpu = m_D3D11->gpu;
	return m_Gpu != nullptr;
}

bool VideoRenderer_LibPlacebo::Presenter::CreateVulkan()
{
	if (!g_Api.vulkan_create || !g_Api.vulkan_destroy || !g_Api.vulkan_create_swapchain)
		return false;

	m_VulkanModule = ::LoadLibraryW(L"vulkan-1.dll");
	if (m_VulkanModule == nullptr) {
		const std::wstring Local = FindPlaceboDll();
		if (!Local.empty()) {
			const size_t Slash = Local.find_last_of(L"\\/");
			const std::wstring Path = Local.substr(0, Slash) + L"\\vulkan-1.dll";
			m_VulkanModule = ::LoadLibraryW(Path.c_str());
		}
	}
	if (m_VulkanModule == nullptr)
		return false;

	auto GetProc = reinterpret_cast<PFN_vkGetInstanceProcAddr>(::GetProcAddress(m_VulkanModule, "vkGetInstanceProcAddr"));
	if (GetProc == nullptr)
		return false;

	auto CreateInstance = reinterpret_cast<PFN_vkCreateInstance>(GetProc(nullptr, "vkCreateInstance"));
	if (CreateInstance == nullptr)
		return false;

	const char *Extensions[] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME };
	VkApplicationInfo App = {};
	App.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	App.pApplicationName = "TVTest";
	App.apiVersion = VK_API_VERSION_1_2;
	VkInstanceCreateInfo Inst = {};
	Inst.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
	Inst.pApplicationInfo = &App;
	Inst.enabledExtensionCount = 2;
	Inst.ppEnabledExtensionNames = Extensions;
	if (CreateInstance(&Inst, nullptr, &m_VkInstance) != VK_SUCCESS)
		return false;

	auto CreateSurface = reinterpret_cast<PFN_vkCreateWin32SurfaceKHR>(GetProc(m_VkInstance, "vkCreateWin32SurfaceKHR"));
	if (CreateSurface == nullptr)
		return false;

	VkWin32SurfaceCreateInfoKHR Surface = {};
	Surface.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
	Surface.hinstance = ::GetModuleHandleW(nullptr);
	Surface.hwnd = m_hwnd;
	if (CreateSurface(m_VkInstance, &Surface, nullptr, &m_VkSurface) != VK_SUCCESS)
		return false;

	struct pl_vulkan_params Params = {};
	Params.get_proc_addr = GetProc;
	Params.instance = m_VkInstance;
	Params.surface = m_VkSurface;
	Params.allow_software = true;
	Params.queue_count = 1;
	m_Vulkan = g_Api.vulkan_create(m_Log, &Params);
	if (m_Vulkan == nullptr)
		return false;
	m_Gpu = m_Vulkan->gpu;
	return m_Gpu != nullptr;
}

void VideoRenderer_LibPlacebo::Presenter::DestroyDevice()
{
	ReleasePlanes();
	if (m_Renderer != nullptr) {
		g_Api.renderer_destroy(&m_Renderer);
		m_Renderer = nullptr;
	}
	if (m_Swapchain != nullptr) {
		g_Api.swapchain_destroy(&m_Swapchain);
		m_Swapchain = nullptr;
	}
	if (m_D3D11 != nullptr) {
		g_Api.d3d11_destroy(&m_D3D11);
		m_D3D11 = nullptr;
	}
	if (m_Vulkan != nullptr) {
		g_Api.vulkan_destroy(&m_Vulkan);
		m_Vulkan = nullptr;
	}
	if (m_VkSurface != VK_NULL_HANDLE && m_VkInstance != VK_NULL_HANDLE && m_VulkanModule != nullptr) {
		auto GetProc = reinterpret_cast<PFN_vkGetInstanceProcAddr>(::GetProcAddress(m_VulkanModule, "vkGetInstanceProcAddr"));
		if (GetProc != nullptr) {
			auto DestroySurface = reinterpret_cast<PFN_vkDestroySurfaceKHR>(GetProc(m_VkInstance, "vkDestroySurfaceKHR"));
			if (DestroySurface != nullptr)
				DestroySurface(m_VkInstance, m_VkSurface, nullptr);
		}
		m_VkSurface = VK_NULL_HANDLE;
	}
	if (m_VkInstance != VK_NULL_HANDLE && m_VulkanModule != nullptr) {
		auto GetProc = reinterpret_cast<PFN_vkGetInstanceProcAddr>(::GetProcAddress(m_VulkanModule, "vkGetInstanceProcAddr"));
		if (GetProc != nullptr) {
			auto DestroyInstance = reinterpret_cast<PFN_vkDestroyInstance>(GetProc(m_VkInstance, "vkDestroyInstance"));
			if (DestroyInstance != nullptr)
				DestroyInstance(m_VkInstance, nullptr);
		}
		m_VkInstance = VK_NULL_HANDLE;
	}
	if (m_VulkanModule != nullptr) {
		::FreeLibrary(m_VulkanModule);
		m_VulkanModule = nullptr;
	}
	if (m_Log != nullptr) {
		g_Api.log_destroy(&m_Log);
		m_Log = nullptr;
	}
	m_Gpu = nullptr;
}

bool VideoRenderer_LibPlacebo::Presenter::EnsureSwapchain()
{
	if (m_hwnd == nullptr || m_Gpu == nullptr)
		return false;

	RECT rc;
	::GetClientRect(m_hwnd, &rc);
	int Width = std::max(1L, rc.right - rc.left);
	int Height = std::max(1L, rc.bottom - rc.top);

	if (m_Swapchain == nullptr) {
		if (m_D3D11 != nullptr) {
			struct pl_d3d11_swapchain_params Params = {};
			Params.window = m_hwnd;
			Params.width = Width;
			Params.height = Height;
			m_Swapchain = g_Api.d3d11_create_swapchain(m_D3D11, &Params);
		} else if (m_Vulkan != nullptr) {
			struct pl_vulkan_swapchain_params Params = {};
			Params.surface = m_VkSurface;
			Params.present_mode = VK_PRESENT_MODE_FIFO_KHR;
			m_Swapchain = g_Api.vulkan_create_swapchain(m_Vulkan, &Params);
		}
		if (m_Swapchain == nullptr)
			return false;
	}

	if (!g_Api.swapchain_resize(m_Swapchain, &Width, &Height))
		return false;
	m_SwapWidth = Width;
	m_SwapHeight = Height;
	return true;
}

void VideoRenderer_LibPlacebo::Presenter::ReleasePlanes()
{
	if (m_Gpu == nullptr)
		return;
	for (pl_tex &Texture : m_Textures) {
		if (Texture != nullptr)
			g_Api.tex_destroy(m_Gpu, &Texture);
	}
}

bool VideoRenderer_LibPlacebo::Presenter::SetFormat(int Width, int Height, FrameFormat Format, bool BottomUp)
{
	std::lock_guard<std::mutex> Lock(m_Lock);
	if (m_Width != Width || m_Height != Height || m_Format != Format) {
		ReleasePlanes();
		m_Width = Width;
		m_Height = Height;
		m_Format = Format;
	}
	m_BottomUp = BottomUp;
	return true;
}

bool VideoRenderer_LibPlacebo::Presenter::UploadFrame(const BYTE *pData, long Size)
{
	if (pData == nullptr || m_Width <= 0 || m_Height <= 0 || m_Format == FrameFormat::Unknown)
		return false;

	const int Stride = PackedStride(m_Format, m_Width, m_Height, Size);
	struct pl_plane_data Planes[3] = {};
	int PlaneCount = 0;

	auto FillPlane = [](struct pl_plane_data *pPlane, const BYTE *pPixels, int Width, int Height,
			int PixelStride, int RowStride, int Components, const int *Map) {
		pPlane->type = PL_FMT_UNORM;
		pPlane->width = Width;
		pPlane->height = Height;
		pPlane->pixel_stride = static_cast<size_t>(PixelStride);
		pPlane->row_stride = static_cast<size_t>(RowStride);
		pPlane->pixels = pPixels;
		for (int i = 0; i < Components; i++) {
			pPlane->component_size[i] = 8;
			pPlane->component_map[i] = Map[i];
		}
	};

	switch (m_Format) {
	case FrameFormat::NV12: {
		const int MapY[] = {0};
		const int MapUV[] = {1, 2};
		FillPlane(&Planes[0], pData, m_Width, m_Height, 1, Stride, 1, MapY);
		FillPlane(&Planes[1], pData + Stride * m_Height, (m_Width + 1) / 2, (m_Height + 1) / 2, 2, Stride, 2, MapUV);
		PlaneCount = 2;
		break;
	}
	case FrameFormat::YV12:
	case FrameFormat::I420: {
		const int ChromaStride = (Stride + 1) / 2;
		const int ChromaHeight = (m_Height + 1) / 2;
		const BYTE *pY = pData;
		const BYTE *pFirst = pData + Stride * m_Height;
		const BYTE *pSecond = pFirst + ChromaStride * ChromaHeight;
		const int MapY[] = {0};
		const int MapU[] = {1};
		const int MapV[] = {2};
		FillPlane(&Planes[0], pY, m_Width, m_Height, 1, Stride, 1, MapY);
		if (m_Format == FrameFormat::YV12) {
			FillPlane(&Planes[1], pSecond, (m_Width + 1) / 2, ChromaHeight, 1, ChromaStride, 1, MapU);
			FillPlane(&Planes[2], pFirst, (m_Width + 1) / 2, ChromaHeight, 1, ChromaStride, 1, MapV);
		} else {
			FillPlane(&Planes[1], pFirst, (m_Width + 1) / 2, ChromaHeight, 1, ChromaStride, 1, MapU);
			FillPlane(&Planes[2], pSecond, (m_Width + 1) / 2, ChromaHeight, 1, ChromaStride, 1, MapV);
		}
		PlaneCount = 3;
		break;
	}
	case FrameFormat::YUY2: {
		const int Map[] = {0, 1, 0, 2};
		FillPlane(&Planes[0], pData, m_Width, m_Height, 4, Stride, 4, Map);
		Planes[0].component_map[0] = 0;
		Planes[0].component_map[1] = 1;
		Planes[0].component_map[2] = 0;
		Planes[0].component_map[3] = 2;
		PlaneCount = 1;
		break;
	}
	case FrameFormat::RGB32: {
		const int Map[] = {2, 1, 0, 3};
		FillPlane(&Planes[0], pData, m_Width, m_Height, 4, Stride, 4, Map);
		PlaneCount = 1;
		break;
	}
	default:
		return false;
	}

	for (int i = 0; i < PlaneCount; i++) {
		struct pl_plane Plane = {};
		if (!g_Api.upload_plane(m_Gpu, &Plane, &m_Textures[i], &Planes[i]))
			return false;
	}
	return true;
}

bool VideoRenderer_LibPlacebo::Presenter::PresentLocked()
{
	if (!EnsureSwapchain() || m_Renderer == nullptr)
		return false;

	struct pl_swapchain_frame SwapFrame = {};
	if (!g_Api.swapchain_start_frame(m_Swapchain, &SwapFrame))
		return false;

	struct pl_frame Target = {};
	g_Api.frame_from_swapchain(&Target, &SwapFrame);

	struct pl_frame Image = {};
	const int PlaneCount =
		(m_Format == FrameFormat::NV12) ? 2 :
		(m_Format == FrameFormat::YV12 || m_Format == FrameFormat::I420) ? 3 : 1;
	Image.num_planes = PlaneCount;
	for (int i = 0; i < PlaneCount; i++) {
		Image.planes[i].texture = m_Textures[i];
		Image.planes[i].flipped = m_BottomUp;
	}
	if (m_Format == FrameFormat::NV12) {
		Image.planes[0].components = 1;
		Image.planes[0].component_mapping[0] = 0;
		Image.planes[1].components = 2;
		Image.planes[1].component_mapping[0] = 1;
		Image.planes[1].component_mapping[1] = 2;
		Image.repr.sys = PL_COLOR_SYSTEM_BT_709;
		Image.repr.levels = PL_COLOR_LEVELS_LIMITED;
	} else if (m_Format == FrameFormat::YV12 || m_Format == FrameFormat::I420) {
		for (int i = 0; i < 3; i++) {
			Image.planes[i].components = 1;
			Image.planes[i].component_mapping[0] = i;
		}
		Image.repr.sys = PL_COLOR_SYSTEM_BT_709;
		Image.repr.levels = PL_COLOR_LEVELS_LIMITED;
	} else if (m_Format == FrameFormat::YUY2) {
		Image.planes[0].components = 3;
		Image.planes[0].component_mapping[0] = 0;
		Image.planes[0].component_mapping[1] = 1;
		Image.planes[0].component_mapping[2] = 2;
		Image.repr.sys = PL_COLOR_SYSTEM_BT_709;
		Image.repr.levels = PL_COLOR_LEVELS_LIMITED;
	} else {
		Image.planes[0].components = 3;
		Image.planes[0].component_mapping[0] = 0;
		Image.planes[0].component_mapping[1] = 1;
		Image.planes[0].component_mapping[2] = 2;
		Image.repr.sys = PL_COLOR_SYSTEM_RGB;
		Image.repr.levels = PL_COLOR_LEVELS_FULL;
	}
	Image.color.primaries = PL_COLOR_PRIM_BT_709;
	Image.color.transfer = PL_COLOR_TRC_BT_1886;

	RECT Source = m_SourceRect;
	if (Source.right <= Source.left || Source.bottom <= Source.top) {
		Source.left = 0;
		Source.top = 0;
		Source.right = m_Width;
		Source.bottom = m_Height;
	}
	Image.crop.x0 = static_cast<float>(Source.left);
	Image.crop.y0 = static_cast<float>(Source.top);
	Image.crop.x1 = static_cast<float>(Source.right);
	Image.crop.y1 = static_cast<float>(Source.bottom);

	RECT Dest = m_DestRect;
	if (Dest.right <= Dest.left || Dest.bottom <= Dest.top) {
		Dest.left = 0;
		Dest.top = 0;
		Dest.right = m_SwapWidth;
		Dest.bottom = m_SwapHeight;
	}
	Target.crop.x0 = static_cast<float>(Dest.left);
	Target.crop.y0 = static_cast<float>(Dest.top);
	Target.crop.x1 = static_cast<float>(Dest.right);
	Target.crop.y1 = static_cast<float>(Dest.bottom);

	const bool Rendered = g_Api.render_image(m_Renderer, m_Textures[0] ? &Image : nullptr, &Target, g_Api.render_default_params);
	const bool Submitted = g_Api.swapchain_submit_frame(m_Swapchain);
	g_Api.swapchain_swap_buffers(m_Swapchain);
	return Rendered && Submitted;
}

bool VideoRenderer_LibPlacebo::Presenter::DrawSample(const BYTE *pData, long Size)
{
	std::lock_guard<std::mutex> Lock(m_Lock);
	if (!UploadFrame(pData, Size))
		return false;
	m_LastFrame.assign(pData, pData + std::max(0L, Size));
	m_LastSize = Size;
	return PresentLocked();
}

bool VideoRenderer_LibPlacebo::Presenter::Repaint()
{
	std::lock_guard<std::mutex> Lock(m_Lock);
	if (m_LastFrame.empty())
		return false;
	if (!UploadFrame(m_LastFrame.data(), m_LastSize))
		return false;
	return PresentLocked();
}

void VideoRenderer_LibPlacebo::Presenter::SetCrop(const RECT &SourceRect, const RECT &DestRect)
{
	std::lock_guard<std::mutex> Lock(m_Lock);
	m_SourceRect = SourceRect;
	m_DestRect = DestRect;
}

COMMemoryPointer<> VideoRenderer_LibPlacebo::Presenter::CopyCurrentImage()
{
	std::lock_guard<std::mutex> Lock(m_Lock);
	if (m_LastFrame.empty() || m_Width <= 0 || m_Height <= 0)
		return COMMemoryPointer<>();

	const int Stride = PackedStride(m_Format, m_Width, m_Height, m_LastSize);
	const DWORD ImageSize = static_cast<DWORD>(sizeof(BITMAPINFOHEADER) + m_Width * m_Height * 4);
	BYTE *pDib = static_cast<BYTE *>(::CoTaskMemAlloc(ImageSize));
	if (pDib == nullptr)
		return COMMemoryPointer<>();

	auto *pbmi = reinterpret_cast<BITMAPINFOHEADER *>(pDib);
	ZeroMemory(pbmi, sizeof(BITMAPINFOHEADER));
	pbmi->biSize = sizeof(BITMAPINFOHEADER);
	pbmi->biWidth = m_Width;
	pbmi->biHeight = m_Height;
	pbmi->biPlanes = 1;
	pbmi->biBitCount = 32;
	pbmi->biCompression = BI_RGB;
	pbmi->biSizeImage = m_Width * m_Height * 4;

	BYTE *pOut = pDib + sizeof(BITMAPINFOHEADER);
	const BYTE *pSrc = m_LastFrame.data();

	auto Store = [&](int x, int y, int r, int g, int b) {
		BYTE *p = pOut + ((m_Height - 1 - y) * m_Width + x) * 4;
		p[0] = static_cast<BYTE>(std::clamp(b, 0, 255));
		p[1] = static_cast<BYTE>(std::clamp(g, 0, 255));
		p[2] = static_cast<BYTE>(std::clamp(r, 0, 255));
		p[3] = 0;
	};

	for (int y = 0; y < m_Height; y++) {
		for (int x = 0; x < m_Width; x++) {
			int Y = 0, U = 128, V = 128;
			if (m_Format == FrameFormat::RGB32) {
				const int SrcY = m_BottomUp ? (m_Height - 1 - y) : y;
				const BYTE *p = pSrc + SrcY * Stride + x * 4;
				Store(x, y, p[2], p[1], p[0]);
				continue;
			}
			if (m_Format == FrameFormat::YUY2) {
				const BYTE *p = pSrc + y * Stride + (x & ~1) * 2;
				Y = p[(x & 1) ? 2 : 0];
				U = p[1];
				V = p[3];
			} else if (m_Format == FrameFormat::NV12) {
				Y = pSrc[y * Stride + x];
				const BYTE *pUV = pSrc + Stride * m_Height + (y / 2) * Stride + (x & ~1);
				U = pUV[0];
				V = pUV[1];
			} else {
				const int ChromaStride = (Stride + 1) / 2;
				Y = pSrc[y * Stride + x];
				const BYTE *pUBase = pSrc + Stride * m_Height;
				const int ChromaSize = ChromaStride * ((m_Height + 1) / 2);
				const BYTE *pU = (m_Format == FrameFormat::YV12) ? (pUBase + ChromaSize) : pUBase;
				const BYTE *pV = (m_Format == FrameFormat::YV12) ? pUBase : (pUBase + ChromaSize);
				U = pU[(y / 2) * ChromaStride + (x / 2)];
				V = pV[(y / 2) * ChromaStride + (x / 2)];
			}
			const int C = Y - 16;
			const int D = U - 128;
			const int E = V - 128;
			Store(x, y, (298 * C + 409 * E + 128) >> 8, (298 * C - 100 * D - 208 * E + 128) >> 8, (298 * C + 516 * D + 128) >> 8);
		}
	}

	return COMMemoryPointer<>(pDib);
}


static VideoRenderer_LibPlacebo::Presenter *GetPresenter(HWND hwnd)
{
	return reinterpret_cast<VideoRenderer_LibPlacebo::Presenter *>(::GetWindowLongPtr(hwnd, GWLP_USERDATA));
}

static LRESULT CALLBACK LibPlaceboWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch (uMsg) {
	case WM_CREATE:
		{
			auto *pcs = reinterpret_cast<CREATESTRUCT *>(lParam);
			::SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pcs->lpCreateParams));
		}
		return 0;

	case WM_PAINT:
		{
			PAINTSTRUCT ps;
			::BeginPaint(hwnd, &ps);
			auto *pPresenter = GetPresenter(hwnd);
			if (pPresenter != nullptr)
				pPresenter->Repaint();
			::EndPaint(hwnd, &ps);
		}
		return 0;

	case WM_ERASEBKGND:
		return 1;
	}

	return ::DefWindowProc(hwnd, uMsg, wParam, lParam);
}


bool VideoRenderer_LibPlacebo::IsRuntimeAvailable()
{
	return LoadPlaceboApi();
}


VideoRenderer_LibPlacebo::VideoRenderer_LibPlacebo() = default;

VideoRenderer_LibPlacebo::~VideoRenderer_LibPlacebo()
{
	Finalize();
}

bool VideoRenderer_LibPlacebo::Initialize(
	IGraphBuilder *pGraphBuilder, IPin *pInputPin, HWND hwndRender, HWND hwndMessageDrain)
{
	if (pGraphBuilder == nullptr || pInputPin == nullptr || hwndRender == nullptr) {
		SetHRESULTError(E_POINTER);
		return false;
	}
	if (!LoadPlaceboApi()) {
		SetError(HRESULTErrorCode(E_FAIL), LIBISDB_STR("libplacebo を読み込めません。"));
		return false;
	}

	static bool Registered = false;
	HINSTANCE hinst = GetWindowInstance(hwndRender);
	if (!Registered) {
		WNDCLASS wc = {};
		wc.style = CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW;
		wc.lpfnWndProc = LibPlaceboWndProc;
		wc.hInstance = hinst;
		wc.hbrBackground = static_cast<HBRUSH>(::GetStockObject(BLACK_BRUSH));
		wc.lpszClassName = LIBPLACEBO_WINDOW_CLASS;
		if (::RegisterClass(&wc) == 0 && ::GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
			SetWin32Error(::GetLastError(), LIBISDB_STR("libplacebo ウィンドウクラスを登録できません。"));
			return false;
		}
		Registered = true;
	}

	m_Presenter = new Presenter();
	m_hwndVideo = ::CreateWindowEx(
		0, LIBPLACEBO_WINDOW_CLASS, nullptr,
		WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
		0, 0, 16, 16, hwndRender, nullptr, hinst, m_Presenter);
	if (m_hwndVideo == nullptr) {
		delete m_Presenter;
		m_Presenter = nullptr;
		SetWin32Error(::GetLastError(), LIBISDB_STR("libplacebo ウィンドウを作成できません。"));
		return false;
	}
	m_Presenter->SetWindow(m_hwndVideo);

	if (!m_Presenter->Open(m_hwndVideo)) {
		::DestroyWindow(m_hwndVideo);
		m_hwndVideo = nullptr;
		delete m_Presenter;
		m_Presenter = nullptr;
		SetError(HRESULTErrorCode(E_FAIL), LIBISDB_STR("libplacebo の描画デバイスを作成できません。"));
		return false;
	}

	HRESULT hr = S_OK;
	auto *pFilter = new LibPlaceboRendererFilter(m_Presenter, &hr);
	pFilter->AddRef();
	m_Renderer.Attach(pFilter);

	hr = pGraphBuilder->AddFilter(m_Renderer.Get(), L"libplacebo");
	if (FAILED(hr)) {
		SetHRESULTError(hr, LIBISDB_STR("libplacebo をフィルタグラフに追加できません。"));
		Finalize();
		return false;
	}

	IFilterGraph2 *pFilterGraph2 = nullptr;
	hr = pGraphBuilder->QueryInterface(IID_PPV_ARGS(&pFilterGraph2));
	if (FAILED(hr)) {
		SetHRESULTError(hr, LIBISDB_STR("IFilterGraph2を取得できません。"));
		Finalize();
		return false;
	}
	hr = pFilterGraph2->RenderEx(pInputPin, AM_RENDEREX_RENDERTOEXISTINGRENDERERS, nullptr);
	pFilterGraph2->Release();
	if (FAILED(hr)) {
		SetHRESULTError(hr, LIBISDB_STR("映像レンダラを構築できません。"));
		Finalize();
		return false;
	}

	m_GraphBuilder = pGraphBuilder;
	m_hwndRender = hwndRender;
	m_hwndMessageDrain = hwndMessageDrain;
	ResetError();
	return true;
}

bool VideoRenderer_LibPlacebo::Finalize()
{
	if (m_Renderer && m_GraphBuilder)
		m_GraphBuilder->RemoveFilter(m_Renderer.Get());
	m_Renderer.Release();
	m_GraphBuilder.Release();

	if (m_Presenter != nullptr) {
		m_Presenter->Close();
		delete m_Presenter;
		m_Presenter = nullptr;
	}
	if (m_hwndVideo != nullptr) {
		::DestroyWindow(m_hwndVideo);
		m_hwndVideo = nullptr;
	}
	return true;
}

bool VideoRenderer_LibPlacebo::SetVideoPosition(
	int SourceWidth, int SourceHeight, const RECT &SourceRect,
	const RECT &DestRect, const RECT &WindowRect)
{
	if (m_hwndVideo == nullptr || m_Presenter == nullptr)
		return false;

	RECT rcDest = DestRect;
	::OffsetRect(&rcDest, WindowRect.left, WindowRect.top);
	::SetWindowPos(
		m_hwndVideo, HWND_BOTTOM,
		rcDest.left, rcDest.top,
		std::max(1L, rcDest.right - rcDest.left),
		std::max(1L, rcDest.bottom - rcDest.top),
		SWP_NOACTIVATE);

	RECT LocalDest = {0, 0, rcDest.right - rcDest.left, rcDest.bottom - rcDest.top};
	RECT Source = SourceRect;
	if (Source.right <= Source.left || Source.bottom <= Source.top) {
		Source.left = 0;
		Source.top = 0;
		Source.right = SourceWidth;
		Source.bottom = SourceHeight;
	}
	m_Presenter->SetCrop(Source, LocalDest);
	m_Presenter->Repaint();
	return true;
}

bool VideoRenderer_LibPlacebo::GetDestPosition(ReturnArg<RECT> Rect)
{
	if (!Rect || m_hwndVideo == nullptr)
		return false;
	if (!::GetWindowRect(m_hwndVideo, &*Rect))
		return false;
	::MapWindowRect(nullptr, m_hwndRender, &*Rect);
	return true;
}

COMMemoryPointer<> VideoRenderer_LibPlacebo::GetCurrentImage()
{
	if (m_Presenter == nullptr)
		return COMMemoryPointer<>();
	return m_Presenter->CopyCurrentImage();
}

bool VideoRenderer_LibPlacebo::RepaintVideo(HWND hwnd, HDC hdc)
{
	if (m_Presenter == nullptr)
		return false;
	return m_Presenter->Repaint();
}

bool VideoRenderer_LibPlacebo::ShowCursor(bool Show)
{
	m_ShowCursor = Show;
	return true;
}

bool VideoRenderer_LibPlacebo::SetVisible(bool Visible)
{
	if (m_hwndVideo == nullptr)
		return false;
	return ::ShowWindow(m_hwndVideo, Visible ? SW_SHOW : SW_HIDE) != FALSE;
}

} // namespace LibISDB::DirectShow
