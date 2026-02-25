#include "framework.h"
#include "resource.h"

#include <algorithm>
#include <commdlg.h>
#include <fcntl.h>
#include <filesystem>
#include <format>
#include <fstream>
#include <io.h>
#include <iostream>
#include <regex>
#include <shellapi.h>
#include <string>
#include <unordered_map>

#define MAX_LOADSTRING 100

#define IDC_ASAP2_EDIT 1001
#define IDC_ASAP2_BUTTON 1002

#define IDC_MAP_EDIT 1003
#define IDC_MAP_BUTTON 1004

#define IDC_SAVE_EDIT 1005
#define IDC_SAVE_BUTTON 1006

#define IDC_RUN_BUTTON 1007

#define IDC_LOG_EDIT 1001

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

std::wstring asap2_file_path{};
std::wstring map_file_path{};
std::wstring save_file_path{};

ATOM MyRegisterClass(HINSTANCE hInstance);
BOOL InitInstance(HINSTANCE, int);
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK About(HWND, UINT, WPARAM, LPARAM);

std::string run(std::wstring& asap2_file_path, std::wstring& map_file_path, std::wstring& save_file_path);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                      _In_opt_ HINSTANCE hPrevInstance,
                      _In_ LPWSTR lpCmdLine,
                      _In_ int nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if(argv)
    {
        if(argc >= 3)
        {
            for(int i = 1; i < argc; ++i)
            {
                if(wcscmp(argv[i], L"-o") == 0 && i + 1 < argc)
                {
                    save_file_path = argv[i + 1];
                    ++i;
                }
                else
                {
                    std::wstring tmp{argv[i]};
                    std::transform(tmp.cbegin(), tmp.cend(), tmp.begin(), ::toupper);
                    if(tmp.ends_with(L".A2L"))
                    {
                        asap2_file_path.assign(argv[i]);
                    }
                    else if(tmp.ends_with(L".MAP"))
                    {
                        map_file_path.assign(argv[i]);
                    }
                }
            }

            if(!asap2_file_path.empty() && !map_file_path.empty())
            {
                if(save_file_path.empty())
                {
                    std::filesystem::path s{asap2_file_path};
                    s.replace_filename(L"new_" + s.filename().wstring());
                    save_file_path = s.wstring();
                }

                if(!AttachConsole(ATTACH_PARENT_PROCESS))
                {
                    AllocConsole();
                }
                FILE* fp;
                freopen_s(&fp, "CONOUT$", "w", stdout);
                freopen_s(&fp, "CONOUT$", "w", stderr);

                _setmode(_fileno(stdout), _O_U16TEXT);

                std::string tmp{run(asap2_file_path, map_file_path, save_file_path)};
                std::wstring ws{L"\r\nasap2_address_updater, v1.0\r\nCopyright © 2025 by HANZE. All rights reserved.\r\n\r\n"};
                ws.append(tmp.cbegin(), tmp.cend());
                std::wcout << ws << std::endl;

                LocalFree(argv);

                FreeConsole();
                return FALSE;
            }
        }
        LocalFree(argv);
    }

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_ASAP2_ADDRESS_UPDATER, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    if(!InitInstance(hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_ASAP2_ADDRESS_UPDATER));
    MSG msg;

    while(GetMessage(&msg, nullptr, 0, 0))
    {
        if(!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int)msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDC_ASAP2_ADDRESS_UPDATER));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_ASAP2_ADDRESS_UPDATER);
    wcex.lpszClassName = szWindowClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    hInst = hInstance;

    HWND hWnd = CreateWindowW(szWindowClass,
                              szTitle,
                              /*WS_OVERLAPPEDWINDOW*/ WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                              CW_USEDEFAULT,
                              0,
                              520,
                              400,
                              nullptr,
                              nullptr,
                              hInstance,
                              nullptr);

    if(!hWnd)
    {
        return FALSE;
    }

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    return TRUE;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    static HWND hEditAsap2, hButtonAsap2;
    static HWND hEditMap, hButtonMap;
    static HWND hEditSave, hButtonSave;
    static HWND hEditLog;
    static HWND hButtonRun;
    static HFONT hFont;

    switch(message)
    {
        case WM_CREATE:
        {
            hEditAsap2 = CreateWindowW(
                L"EDIT",
                L"",
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_LEFT | ES_AUTOHSCROLL | ES_READONLY,
                20,
                20,
                400,
                26,
                hWnd,
                (HMENU)IDC_ASAP2_EDIT,
                (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE),
                nullptr);

            hButtonAsap2 = CreateWindowW(
                L"BUTTON",
                L"A2L",
                WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                425,
                18,
                60,
                30,
                hWnd,
                (HMENU)IDC_ASAP2_BUTTON,
                (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE),
                nullptr);

            hEditMap = CreateWindowW(
                L"EDIT",
                L"",
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_LEFT | ES_AUTOHSCROLL | ES_READONLY,
                20,
                60,
                400,
                26,
                hWnd,
                (HMENU)IDC_MAP_EDIT,
                (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE),
                nullptr);

            hButtonMap = CreateWindowW(
                L"BUTTON",
                L"MAP",
                WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                425,
                58,
                60,
                30,
                hWnd,
                (HMENU)IDC_MAP_BUTTON,
                (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE),
                nullptr);

            hEditSave = CreateWindowW(
                L"EDIT",
                L"",
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_LEFT | ES_AUTOHSCROLL | ES_READONLY,
                20,
                100,
                400,
                26,
                hWnd,
                (HMENU)IDC_SAVE_EDIT,
                (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE),
                nullptr);

            hButtonSave = CreateWindowW(
                L"BUTTON",
                L"OUT",
                WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                425,
                98,
                60,
                30,
                hWnd,
                (HMENU)IDC_SAVE_BUTTON,
                (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE),
                nullptr);

            hEditLog = CreateWindowW(
                L"EDIT",
                L"",
                WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | WS_HSCROLL | ES_LEFT | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_READONLY | ES_MULTILINE,
                20,
                140,
                465,
                128,
                hWnd,
                (HMENU)IDC_LOG_EDIT,
                (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE),
                nullptr);

            hButtonRun = CreateWindowW(
                L"BUTTON",
                L"RUN",
                WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                230,
                288,
                60,
                30,
                hWnd,
                (HMENU)IDC_RUN_BUTTON,
                (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE),
                nullptr);

            hFont = CreateFontW(
                20,
                0,
                0,
                0,
                FW_NORMAL,
                FALSE,
                FALSE,
                FALSE,
                DEFAULT_CHARSET,
                OUT_OUTLINE_PRECIS,
                CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY,
                VARIABLE_PITCH,
                L"Microsoft YaHei");

            SendMessageW(hEditAsap2, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessageW(hButtonAsap2, WM_SETFONT, (WPARAM)hFont, TRUE);

            SendMessageW(hEditMap, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessageW(hButtonMap, WM_SETFONT, (WPARAM)hFont, TRUE);

            SendMessageW(hEditSave, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessageW(hButtonSave, WM_SETFONT, (WPARAM)hFont, TRUE);

            SendMessageW(hEditLog, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessageW(hEditLog, EM_SETWORDBREAKPROC, 0, 0);

            SendMessageW(hButtonRun, WM_SETFONT, (WPARAM)hFont, TRUE);

            return 0;
        }
        case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            switch(wmId)
            {
                case IDC_ASAP2_BUTTON:
                {
                    wchar_t buffer[MAX_PATH]{};
                    OPENFILENAMEW open_asap2_file = {};
                    open_asap2_file.lStructSize = sizeof(open_asap2_file);
                    open_asap2_file.hwndOwner = hWnd;
                    open_asap2_file.lpstrFile = buffer;
                    open_asap2_file.nMaxFile = MAX_PATH;
                    open_asap2_file.lpstrFilter = L"ASAP2 File (*.a2l)\0*.a2l\0";
                    open_asap2_file.nFilterIndex = 1;
                    open_asap2_file.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;

                    if(GetOpenFileNameW(&open_asap2_file))
                    {
                        asap2_file_path.assign(buffer);
                        SetWindowTextW(hEditAsap2, asap2_file_path.data());
                    }

                    break;
                }
                case IDC_MAP_BUTTON:
                {
                    wchar_t buffer[MAX_PATH]{};
                    OPENFILENAMEW open_map_file = {};
                    open_map_file.lStructSize = sizeof(open_map_file);
                    open_map_file.hwndOwner = hWnd;
                    open_map_file.lpstrFile = buffer;
                    open_map_file.nMaxFile = MAX_PATH;
                    open_map_file.lpstrFilter = L"MAP File (*.map)\0*.map\0";
                    open_map_file.nFilterIndex = 1;
                    open_map_file.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;

                    if(GetOpenFileNameW(&open_map_file))
                    {
                        map_file_path.assign(buffer);
                        SetWindowTextW(hEditMap, map_file_path.data());
                    }

                    break;
                }
                case IDC_SAVE_BUTTON:
                {
                    wchar_t buffer[MAX_PATH]{};
                    OPENFILENAMEW open_save_file = {};
                    open_save_file.lStructSize = sizeof(open_save_file);
                    open_save_file.hwndOwner = hWnd;
                    open_save_file.lpstrFile = buffer;
                    open_save_file.nMaxFile = MAX_PATH;
                    open_save_file.lpstrFilter = L"Save ASAP2 File (*.a2l)\0*.a2l\0";
                    open_save_file.nFilterIndex = 1;
                    open_save_file.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;

                    if(GetSaveFileNameW(&open_save_file))
                    {
                        save_file_path.assign(buffer);
                        std::wstring save_file_path_upper{save_file_path};
                        std::transform(save_file_path.cbegin(), save_file_path.cend(), save_file_path_upper.begin(), ::toupper);
                        if(!save_file_path_upper.ends_with(L".A2L"))
                        {
                            save_file_path += L".a2l";
                        }

                        SetWindowTextW(hEditSave, save_file_path.data());
                    }

                    break;
                }
                case IDC_RUN_BUTTON:
                {
                    std::string tmp{run(asap2_file_path, map_file_path, save_file_path)};
                    std::wstring ws{L"\r\nasap2_address_updater, v1.0\r\nCopyright © 2025 by HANZE. All rights reserved.\r\n\r\n"};
                    ws.append(tmp.cbegin(), tmp.cend());
                    SetWindowTextW(hEditLog, ws.data());
                    break;
                }
                case IDM_ABOUT:
                {
                    DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                    break;
                }
                case IDM_EXIT:
                {
                    DestroyWindow(hWnd);
                    break;
                }
                default:
                {
                    return DefWindowProc(hWnd, message, wParam, lParam);
                }
            }
            break;
        }
        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            EndPaint(hWnd, &ps);
            break;
        }
        case WM_DESTROY:
        {
            if(hFont)
            {
                DeleteObject(hFont);
            }
            PostQuitMessage(0);
            break;
        }
        default:
        {
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
    }
    return 0;
}

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch(message)
    {
        case WM_INITDIALOG:
            return (INT_PTR)TRUE;

        case WM_COMMAND:
            if(LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
            {
                EndDialog(hDlg, LOWORD(wParam));
                return (INT_PTR)TRUE;
            }
            break;
    }
    return (INT_PTR)FALSE;
}

std::string run(std::wstring& asap2_file_path, std::wstring& map_file_path, std::wstring& save_file_path)
{
    std::string r{};
    if(asap2_file_path.empty() || map_file_path.empty() || save_file_path.empty())
    {
        r += "empty file path\r\n";
        return r + "\r\nresult: error\r\n";
    }

    try
    {
        std::filesystem::path asap2_fp{asap2_file_path};
        std::filesystem::path map_fp{map_file_path};
        std::filesystem::path save_fp{save_file_path};

        if(!std::filesystem::exists(asap2_fp) || !std::filesystem::exists(map_fp))
        {
            r += "file not exits\r\n";
            return r + "\r\nresult: error\r\n";
        }

        std::ifstream asap2_fstream{asap2_fp};
        std::ifstream map_fstream{map_fp};
        if(!asap2_fstream.is_open() || !map_fstream.is_open())
        {
            r += "file open failed\r\n";
            return r + "\r\nresult: error\r\n";
        }

        std::string asap2_content{std::istreambuf_iterator<char>(asap2_fstream), std::istreambuf_iterator<char>{}};
        std::string map_content{std::istreambuf_iterator<char>(map_fstream), std::istreambuf_iterator<char>{}};

        // map file
        std::unordered_map<std::string, std::string> name_to_address{};
        {
            std::regex map_regex(R"(\s(\w+)\s+0[xX]([a-fA-F0-9']+)\s+0[xX][a-fA-F0-9']+\s+[dD]ata\s+)");
            for(std::sregex_iterator iter(map_content.begin(), map_content.end(), map_regex), end_it; iter != end_it; ++iter)
            {
                std::smatch match = *iter;
                std::string match_str_2 = match.str(2);
                match_str_2.erase(std::remove(match_str_2.begin(), match_str_2.end(), '\''), match_str_2.end());
                std::transform(match_str_2.cbegin(), match_str_2.cend(), match_str_2.begin(), ::toupper);
                name_to_address[match.str(1)] = "0x" + match_str_2;
            }
        }

        // asap2 file
        std::vector<std::string_view> new_asap2_file__parts{};
        {
            std::regex asap2_regex_space(R"(^\s+)");
            std::regex asap2_regex_multi_line_comment(R"(^[/][*][^*]*[*]+([^*/][^*]*[*]+)*[/])");
            std::regex asap2_regex_single_line_comment(R"(^//.*)");

            std::regex asap2_regex_begin(R"(^/begin)");
            std::regex asap2_regex_end(R"(^/end)");
            std::regex asap2_regex_address(R"(^0[xX][0-9a-fA-F]+)");

            std::regex asap2_regex_characteristic(R"(^CHARACTERISTIC)");
            std::regex asap2_regex_axis_pts(R"(^AXIS_PTS)");
            std::regex asap2_regex_measurement(R"(^MEASUREMENT)");

            std::regex asap2_regex_ecu_address(R"(^ECU_ADDRESS)");

            std::regex asap2_regex_com(R"(^[^"/\s]+)");
            std::regex asap2_regex_str(R"(^(\"(\\.|[^\\"])*\")*)");

            std::smatch asap2_match;

            std::string::const_iterator begin_iter{asap2_content.cbegin()};
            std::string::const_iterator end_iter{asap2_content.cbegin()};

            std::vector<int> modes{0};
            std::string current_key{};
            while(end_iter != asap2_content.cend())
            {
                if(std::regex_search(end_iter, asap2_content.cend(), asap2_match, asap2_regex_multi_line_comment, std::regex_constants::match_flag_type::match_continuous))
                {
                    end_iter = asap2_match[0].second;
                    continue;
                }
                if(std::regex_search(end_iter, asap2_content.cend(), asap2_match, asap2_regex_single_line_comment, std::regex_constants::match_flag_type::match_continuous))
                {
                    end_iter = asap2_match[0].second;
                    continue;
                }
                if(std::regex_search(end_iter, asap2_content.cend(), asap2_match, asap2_regex_space, std::regex_constants::match_flag_type::match_continuous))
                {
                    end_iter = asap2_match[0].second;
                    continue;
                }

                if(std::regex_search(end_iter, asap2_content.cend(), asap2_match, asap2_regex_begin, std::regex_constants::match_flag_type::match_continuous))
                {
                    end_iter = asap2_match[0].second;
                    modes.push_back(1);
                    continue;
                }
                if(std::regex_search(end_iter, asap2_content.cend(), asap2_match, asap2_regex_end, std::regex_constants::match_flag_type::match_continuous))
                {
                    end_iter = asap2_match[0].second;
                    while(modes.back() != 1)
                    {
                        modes.pop_back();
                    }
                    modes.pop_back();
                    continue;
                }

                if(modes.back() == 1)
                {
                    if(std::regex_search(end_iter, asap2_content.cend(), asap2_match, asap2_regex_characteristic, std::regex_constants::match_flag_type::match_continuous))
                    {
                        end_iter = asap2_match[0].second;
                        modes.push_back(100);
                        continue;
                    }
                    if(std::regex_search(end_iter, asap2_content.cend(), asap2_match, asap2_regex_measurement, std::regex_constants::match_flag_type::match_continuous))
                    {
                        end_iter = asap2_match[0].second;
                        modes.push_back(200);
                        continue;
                    }
                    if(std::regex_search(end_iter, asap2_content.cend(), asap2_match, asap2_regex_axis_pts, std::regex_constants::match_flag_type::match_continuous))
                    {
                        end_iter = asap2_match[0].second;
                        modes.push_back(300);
                        continue;
                    }
                }

                if(std::regex_search(end_iter, asap2_content.cend(), asap2_match, asap2_regex_ecu_address, std::regex_constants::match_flag_type::match_continuous))
                {
                    end_iter = asap2_match[0].second;
                    switch(modes.back())
                    {
                        case 202:
                        {
                            modes.push_back(modes.back() + 1);
                            break;
                        }
                    }
                    continue;
                }

                if(std::regex_search(end_iter, asap2_content.cend(), asap2_match, asap2_regex_address, std::regex_constants::match_flag_type::match_continuous))
                {
                    end_iter = asap2_match[0].second;
                    switch(modes.back())
                    {
                        case 103:
                        case 203:
                        case 302:
                        {
                            new_asap2_file__parts.push_back({begin_iter, asap2_match[0].first});
                            if(name_to_address.contains(current_key))
                            {
                                new_asap2_file__parts.push_back(name_to_address[current_key]);
                                r += std::format("find new address of {} from map, {}\r\n", current_key, new_asap2_file__parts.back());
                            }
                            else
                            {
                                new_asap2_file__parts.push_back({asap2_match[0].first, asap2_match[0].second});
                                r += std::format("not find address of {}, using address of a2l, {}\r\n", current_key, asap2_match.str());
                            }
                            begin_iter = end_iter;
                            modes.push_back(modes.back() + 1);
                            break;
                        }
                    }
                    continue;
                }

                if(std::regex_search(end_iter, asap2_content.cend(), asap2_match, asap2_regex_com, std::regex_constants::match_flag_type::match_continuous))
                {
                    end_iter = asap2_match[0].second;
                    switch(modes.back())
                    {
                        case 1:
                        {
                            modes.push_back(400);
                            break;
                        }
                        case 100:
                        case 200:
                        case 300:
                        {
                            current_key = asap2_match.str();
                            modes.push_back(modes.back() + 1);
                            break;
                        }
                        case 102:
                        {
                            modes.push_back(modes.back() + 1);
                            break;
                        }
                    }
                    continue;
                }

                if(std::regex_search(end_iter, asap2_content.cend(), asap2_match, asap2_regex_str, std::regex_constants::match_flag_type::match_continuous))
                {
                    end_iter = asap2_match[0].second;
                    switch(modes.back())
                    {
                        case 101:
                        case 201:
                        case 301:
                        {
                            modes.push_back(modes.back() + 1);
                            break;
                        }
                    }
                    continue;
                }
            }
            new_asap2_file__parts.push_back({begin_iter, end_iter});
            begin_iter = end_iter;
        }

        std::ofstream save_fstream(save_fp, std::ios::binary);
        for(auto& part: new_asap2_file__parts)
        {
            save_fstream.write(part.data(), part.size());
        }

        return r + "\r\nresult: ok\r\n";
    }
    catch(const std::exception& e)
    {
        r += e.what();
        return r + "\r\nresult: error\r\n";
    }
}
