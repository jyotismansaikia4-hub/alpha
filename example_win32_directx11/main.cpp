#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include <d3d11.h>
#include <tchar.h>
#include <cstring>
#include <sstream>

// Data
static ID3D11Device* g_pd3dDevice = nullptr;
static ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;
static IDXGISwapChain* g_pSwapChain = nullptr;
static bool g_SwapChainOccluded = false;
static UINT g_ResizeWidth = 0, g_ResizeHeight = 0;
static ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;


std::string NumberToWords(int num) {
    static const char* below20[] = { "zero","one","two","three","four","five","six","seven","eight","nine",
                                    "ten","eleven","twelve","thirteen","fourteen","fifteen","sixteen",
                                    "seventeen","eighteen","nineteen" };
    static const char* tens[] = { "","","twenty","thirty","forty","fifty","sixty","seventy","eighty","ninety" };

    if (num < 20) return below20[num];
    if (num < 100) {
        return std::string(tens[num / 10]) + (num % 10 ? "-" + std::string(below20[num % 10]) : "");
    }
    if (num < 1000) {
        return std::string(below20[num / 100]) + " hundred" + (num % 100 ? " " + NumberToWords(num % 100) : "");
    }
    return std::to_string(num); // fallback
}


// Forward declarations
bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

int main(int, char**)
{
    ImGui_ImplWin32_EnableDpiAwareness();
    float main_scale = ImGui_ImplWin32_GetDpiScaleForMonitor(::MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY));

    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"ImGui Example", nullptr };
    ::RegisterClassExW(&wc);

    HWND hwnd = ::CreateWindowW(wc.lpszClassName, L"ALPHA Expression Comparator",
        WS_POPUP | WS_VISIBLE,
        0, 0, 1920, 1080, nullptr, nullptr, wc.hInstance, nullptr);

    if (!CreateDeviceD3D(hwnd))
    {
        CleanupDeviceD3D();
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    ::ShowWindow(hwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 0.0f;
    style.WindowBorderSize = 0.0f;
    style.ScaleAllSizes(main_scale);

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    bool open = true;
    ImVec4 clear_color = ImVec4(0.1f, 0.1f, 0.2f, 1.00f);

    bool done = false;
    while (!done)
    {
        MSG msg;
        while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE))
        {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
                done = true;
        }
        if (done) break;

        if (g_SwapChainOccluded)
        {
            ::Sleep(10);
            continue;
        }


       
        



        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // LIVE CALCULATION - Updated every frame
        static char buffer[256] = "";
        static char left_result[64] = "";
        static char full_result[256] = "";

        ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBackground;

        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("Main", &open, flags);

        // ALPHA TITLE
        {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 5));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
            ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.0f);

            ImGui::PushFont(io.Fonts->AddFontDefault(), ImGui::GetStyle().FontSizeBase * 1.3f);
            ImGui::SetCursorPos(ImVec2(15, 8));
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "ALPHA");
            ImGui::PopFont();
            ImGui::PopStyleVar(4);
        }

        // CLOSE BUTTON
        {
            ImGui::SetCursorPos(ImVec2(io.DisplaySize.x - 45, 5));
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.8f, 0.2f, 0.2f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(1.0f, 0.1f, 0.1f, 1.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 5.0f);

            if (ImGui::Button("X", ImVec2(30, 25)))
                done = true;

            ImGui::PopStyleVar(1);
            ImGui::PopStyleColor(3);
        }

        // Main title
        {
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(15.0f, 15.0f));
            ImGui::PushFont(io.Fonts->AddFontDefault(), ImGui::GetStyle().FontSizeBase * 1.8f);
            ImGui::SetCursorPosY(50);
            ImGui::TextColored(ImVec4(1, 1, 0, 1), "Live Expression Comparator");
            ImGui::PopFont();
            ImGui::PopStyleVar(1);
        }

        ImGui::SetCursorPosY(120);
        ImGui::Separator();
        ImGui::Spacing();

        // MAIN INPUT BOX
        {
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10.0f, 15.0f));
            ImGui::SetNextItemWidth(700.0f);
            ImGui::InputText("##expression", buffer, IM_ARRAYSIZE(buffer));
            ImGui::PopStyleVar(1);
        }

       // ImGui::Spacing();

        // After input box
        {
            int num = 0;  // ✅ define here
            std::stringstream ss(buffer);
            if (ss >> num) {
                std::string words = NumberToWords(num);

                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.9f, 0.9f, 0.2f, 1.0f));
                ImGui::Text("In words: %s", words.c_str());
                ImGui::PopStyleColor();
            }
        }

        // 🔤 NUMBER TO WORDS
        {
            int num = 0;
            std::stringstream ss(buffer);
            if (ss >> num) {
                std::string words = NumberToWords(num);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.9f, 0.9f, 0.2f, 1.0f));
                ImGui::Text("In words: %s", words.c_str());
                ImGui::PopStyleColor();
            }
        }

        ImGui::Spacing();



       



        // 🔥 LIVE LEFT SIDE CALCULATION 🔥
        {
            std::stringstream ss(buffer);
            int ln1 = 0, ln2 = 0;
            char op1 = 0;

            if (ss >> ln1 >> op1 >> ln2) {
                int leftResult = 0;
                bool valid = true;

                switch (op1) {
                case '+': leftResult = ln1 + ln2; break;
                case '-': leftResult = ln1 - ln2; break;
                case '*': leftResult = ln1 * ln2; break;
                case '/':
                    if (ln2 == 0) valid = false;
                    else leftResult = ln1 / ln2;
                    break;
                default: valid = false; break;
                }

                if (valid) {
                    snprintf(left_result, sizeof(left_result), "%d %c %d = %d ✓", ln1, op1, ln2, leftResult);
                }
                else {
                    snprintf(left_result, sizeof(left_result), "%d %c %d = ERROR", ln1, op1, ln2);
                }
            }
            else {
                left_result[0] = '\0';  // ✅ REMOVED: No placeholder text
            }
        }

        // FULL COMPARISON
        {
            int ln1 = 0, ln2 = 0, rn1 = 0, rn2 = 0;
            char op1 = 0, op2 = 0, question = 0;
            std::stringstream ss(buffer);

            if (ss >> ln1 >> op1 >> ln2 >> question >> rn1 >> op2 >> rn2) {
                int leftResult = 0, rightResult = 0;
                bool valid = true;

                switch (op1) {
                case '+': leftResult = ln1 + ln2; break;
                case '-': leftResult = ln1 - ln2; break;
                case '*': leftResult = ln1 * ln2; break;
                case '/':
                    if (ln2 == 0) { valid = false; }
                    else leftResult = ln1 / ln2;
                    break;
                default: valid = false; break;
                }

                if (valid) {
                    switch (op2) {
                    case '+': rightResult = rn1 + rn2; break;
                    case '-': rightResult = rn1 - rn2; break;
                    case '*': rightResult = rn1 * rn2; break;
                    case '/':
                        if (rn2 == 0) { valid = false; }
                        else rightResult = rn1 / rn2;
                        break;
                    default: valid = false; break;
                    }
                }

                if (valid) {
                    char sign = (leftResult > rightResult) ? '>' : (leftResult < rightResult) ? '<' : '=';
                    snprintf(full_result, sizeof(full_result), "%d %c %d ? %d %c %d\n(%d %c %d)",
                        ln1, op1, ln2, rn1, op2, rn2, leftResult, sign, rightResult);
                }
                else {
                    strcpy(full_result, "");
                }
            }
            else {
                strcpy(full_result, "");
            }
        }

        ImGui::Separator();

        // LEFT RESULT DISPLAY (NO TITLE) ✅ REMOVED
        {
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.2f, 0.4f, 0.2f, 0.8f));
            ImGui::PushFont(io.Fonts->AddFontDefault(), ImGui::GetStyle().FontSizeBase * 1.4f);
            ImGui::SetNextItemWidth(700.0f);
            ImGui::InputTextMultiline("##left_result", left_result, IM_ARRAYSIZE(left_result),
                ImVec2(700, 80), ImGuiInputTextFlags_ReadOnly);
            ImGui::PopFont();
            ImGui::PopStyleColor(1);
        }

        // FULL COMPARISON RESULT
        if (strlen(full_result) > 0) {
            ImGui::Spacing();
            ImGui::Separator();
            {
                ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.3f, 0.2f, 0.6f, 0.8f));
                ImGui::PushFont(io.Fonts->AddFontDefault(), ImGui::GetStyle().FontSizeBase * 1.4f);
                ImGui::TextColored(ImVec4(1.0f, 0.8f, 1.0f, 1.0f), "Full Comparison:");
                ImGui::PopFont();
                ImGui::Separator();
                ImGui::SetNextItemWidth(700.0f);
                ImGui::InputTextMultiline("##full_result", full_result, IM_ARRAYSIZE(full_result),
                    ImVec2(700, 100), ImGuiInputTextFlags_ReadOnly);
                ImGui::PopStyleColor(1);
            }
        }

        ImGui::End();

        ImGui::Render();
        const float clear_color_with_alpha[4] = { clear_color.x * clear_color.w, clear_color.y * clear_color.w, clear_color.z * clear_color.w, clear_color.w };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color_with_alpha);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        HRESULT hr = g_pSwapChain->Present(1, 0);
        g_SwapChainOccluded = (hr == DXGI_STATUS_OCCLUDED);
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupDeviceD3D();
    ::DestroyWindow(hwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return 0;
}

// DirectX functions (unchanged)
bool CreateDeviceD3D(HWND hWnd)
{
    DXGI_SWAP_CHAIN_DESC sd;
    memset(&sd, 0, sizeof(sd));
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res == DXGI_ERROR_UNSUPPORTED)
        res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res != S_OK)
        return false;

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D()
{
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
}

void CreateRenderTarget()
{
    ID3D11Texture2D* pBackBuffer;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
    pBackBuffer->Release();
}

void CleanupRenderTarget()
{
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = nullptr; }
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg)
    {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            return 0;
        g_ResizeWidth = (UINT)LOWORD(lParam);
        g_ResizeHeight = (UINT)HIWORD(lParam);
        if (g_pd3dDevice != nullptr && g_mainRenderTargetView != nullptr)
        {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            CreateRenderTarget();
        }
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU)
            return 0;
        break;
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}





