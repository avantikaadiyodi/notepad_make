#ifndef UNICODE
#define UNICODE
#endif

#include <windows.h>
#include <commdlg.h>
#include <iostream>
#include <string>
#include <ctime>

// Versioning
const wchar_t APP_TITLE[] = L"Notepad Clone";
const wchar_t VERSION_STR[] = L"1.0.2";

// Menu Command IDs
#define ID_FILE_NEW 1001
#define ID_FILE_OPEN 1002
#define ID_FILE_SAVE 1003
#define ID_FILE_SAVEAS 1004
#define ID_FILE_EXIT 1005

#define ID_EDIT_UNDO 2001
#define ID_EDIT_CUT 2002
#define ID_EDIT_COPY 2003
#define ID_EDIT_PASTE 2004
#define ID_EDIT_DELETE 2005
#define ID_EDIT_SELECTALL 2006
#define ID_EDIT_TIMEDATE 2007

#define ID_FORMAT_WORDWRAP 3001
#define ID_FORMAT_FONT 3002
#define ID_FORMAT_FONT_INC 3003
#define ID_FORMAT_FONT_DEC 3004

#define ID_THEME_YELLOW_BLACK 4001
#define ID_THEME_WHITE_PINK 4002
#define ID_THEME_BLACK_WHITE 4003

#define ID_HELP_ABOUT 5001

// Global variables
HWND hEdit;
HFONT hFont = NULL;
LOGFONT lfFont; // logical font structure
int g_fontSizePts = 10; // Default Point Size

COLORREF g_textColor = RGB(0, 0, 0);       
COLORREF g_bkColor = RGB(255, 255, 255);   
HBRUSH g_hbrRef = NULL;                     
wchar_t szFileName[MAX_PATH] = L"";
BOOL bWordWrap = FALSE;

// Helper: Set Window Title
void SetWindowTitle(HWND hwnd, const wchar_t* path) {
    std::wstring title;
    if (wcslen(path) == 0) {
        title = L"Untitled - ";
    } else {
        title = path;
        title += L" - ";
    }
    title += APP_TITLE;
    SetWindowText(hwnd, title.c_str());
}

// Helper: Update Font from Point Size
void UpdateFontFromPoints(HWND hwnd) {
    HDC hdc = GetDC(hwnd);
    // Height = -MulDiv(PointSize, GetDeviceCaps(hDC, LOGPIXELSY), 72);
    lfFont.lfHeight = -MulDiv(g_fontSizePts, GetDeviceCaps(hdc, LOGPIXELSY), 72);
    ReleaseDC(hwnd, hdc);

    if (hFont) DeleteObject(hFont);
    hFont = CreateFontIndirect(&lfFont);
    SendMessage(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
}

// Helper: Initial Font
void InitDefaultFont(HWND hwnd) {
    GetObject(GetStockObject(DEFAULT_GUI_FONT), sizeof(LOGFONT), &lfFont);
    wcscpy_s(lfFont.lfFaceName, L"Consolas");
    g_fontSizePts = 11; // Default pt
    UpdateFontFromPoints(hwnd);
}

// File Operations
void DoFileNew(HWND hwnd) {
    SetWindowText(hEdit, L"");
    szFileName[0] = L'\0';
    SetWindowTitle(hwnd, szFileName);
}

void DoFileOpen(HWND hwnd) {
    OPENFILENAME ofn;
    wchar_t szFile[MAX_PATH] = L"";

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = L"Text Documents (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;

    if (GetOpenFileName(&ofn) == TRUE) {
        HANDLE hFile = CreateFile(ofn.lpstrFile, GENERIC_READ, FILE_SHARE_READ, NULL,
            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        
        if (hFile != INVALID_HANDLE_VALUE) {
            DWORD dwFileSize = GetFileSize(hFile, NULL);
            if (dwFileSize != 0xFFFFFFFF) {
                char* pszFileText = (char*)GlobalAlloc(GPTR, dwFileSize + 1);
                if (pszFileText != NULL) {
                    DWORD dwRead;
                    if (ReadFile(hFile, pszFileText, dwFileSize, &dwRead, NULL)) {
                        pszFileText[dwFileSize] = 0; // Null terminate
                        SetWindowTextA(hEdit, pszFileText);
                        wcscpy_s(szFileName, ofn.lpstrFile);
                        SetWindowTitle(hwnd, szFileName);
                    }
                    GlobalFree(pszFileText);
                }
            }
            CloseHandle(hFile);
        }
    }
}

BOOL DoFileSave(HWND hwnd, BOOL bSaveAs) {
    if (bSaveAs || wcslen(szFileName) == 0) {
        OPENFILENAME ofn;
        wchar_t szFile[MAX_PATH] = L"";
        if (wcslen(szFileName) > 0) wcscpy_s(szFile, szFileName);

        ZeroMemory(&ofn, sizeof(ofn));
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd;
        ofn.lpstrFile = szFile;
        ofn.nMaxFile = sizeof(szFile);
        ofn.lpstrFilter = L"Text Documents (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
        ofn.lpstrDefExt = L"txt";

        if (GetSaveFileName(&ofn) == TRUE) {
            wcscpy_s(szFileName, ofn.lpstrFile);
            SetWindowTitle(hwnd, szFileName);
        } else {
            return FALSE;
        }
    }

    HANDLE hFile = CreateFile(szFileName, GENERIC_WRITE, 0, NULL,
        CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    
    if (hFile != INVALID_HANDLE_VALUE) {
        DWORD dwTextLength = GetWindowTextLengthA(hEdit);
        if (dwTextLength > 0) {
            char* pszText = (char*)GlobalAlloc(GPTR, dwTextLength + 1);
            if (pszText != NULL) {
                GetWindowTextA(hEdit, pszText, dwTextLength + 1);
                DWORD dwWritten;
                WriteFile(hFile, pszText, dwTextLength, &dwWritten, NULL);
                GlobalFree(pszText);
            }
        }
        CloseHandle(hFile);
        return TRUE;
    }
    return FALSE;
}

// Helper: Font Dialog
void DoChooseFont(HWND hwnd) {
    CHOOSEFONT cf;
    ZeroMemory(&cf, sizeof(cf));
    cf.lStructSize = sizeof(cf);
    cf.hwndOwner = hwnd;
    cf.lpLogFont = &lfFont;
    cf.Flags = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT;

    if (ChooseFont(&cf) == TRUE) {
        if (hFont) DeleteObject(hFont);
        hFont = CreateFontIndirect(&lfFont);
        SendMessage(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
        
        // Update pt size variable from new font height
        HDC hdc = GetDC(hwnd);
        // PointSize = -MulDiv(Height, 72, GetDeviceCaps(hDC, LOGPIXELSY));
        g_fontSizePts = -MulDiv(lfFont.lfHeight, 72, GetDeviceCaps(hdc, LOGPIXELSY));
        ReleaseDC(hwnd, hdc);
    }
}

void DoFontResize(HWND hwnd, int delta) {
    g_fontSizePts += delta;
    if (g_fontSizePts < 6) g_fontSizePts = 6;
    if (g_fontSizePts > 120) g_fontSizePts = 120;
    UpdateFontFromPoints(hwnd);
}

// Helper: Theme
void SetTheme(HWND hwnd, COLORREF text, COLORREF bk) {
    g_textColor = text;
    g_bkColor = bk;
    if (g_hbrRef) DeleteObject(g_hbrRef);
    g_hbrRef = CreateSolidBrush(g_bkColor);
    InvalidateRect(hEdit, NULL, TRUE);
}

// Helper: Word Wrap
void ToggleWordWrap(HWND hwnd) {
    bWordWrap = !bWordWrap;
    
    // Changing style requires recreating the control or tricky style manipulation. 
    // Easier for this demo: Destroy and Recreate, preserving text.
    
    // Save Copy
    int len = GetWindowTextLength(hEdit);
    wchar_t* buffer = new wchar_t[len + 1];
    GetWindowText(hEdit, buffer, len + 1);

    DestroyWindow(hEdit);

    DWORD dwStyle = WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_LEFT | ES_MULTILINE | ES_AUTOVSCROLL;
    if (!bWordWrap) dwStyle |= (WS_HSCROLL | ES_AUTOHSCROLL);

    hEdit = CreateWindowEx(
        0, L"EDIT", NULL, 
        dwStyle, 
        0, 0, 0, 0, hwnd, (HMENU)1, 
        (HINSTANCE)GetWindowLongPtr(hwnd, GWLP_HINSTANCE), NULL);

    // Restore State
    SendMessage(hEdit, WM_SETFONT, (WPARAM)hFont, FALSE);
    SetWindowText(hEdit, buffer);
    delete[] buffer;

    // Resize
    RECT rc;
    GetClientRect(hwnd, &rc);
    SetWindowPos(hEdit, NULL, 0, 0, rc.right, rc.bottom, SWP_NOZORDER);

    // Update Menu Checkmark
    HMENU hMenu = GetMenu(hwnd);
    CheckMenuItem(hMenu, ID_FORMAT_WORDWRAP, bWordWrap ? MF_CHECKED : MF_UNCHECKED);
}


LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch(msg) {
        case WM_CREATE: {
            // 1. Create Edit
            hEdit = CreateWindowEx(
                0, L"EDIT", NULL, 
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | 
                ES_LEFT | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL, 
                0, 0, 0, 0, hwnd, (HMENU)1, 
                (HINSTANCE)GetWindowLongPtr(hwnd, GWLP_HINSTANCE), NULL);

            InitDefaultFont(hwnd);
            
            g_hbrRef = CreateSolidBrush(g_bkColor);
            SetWindowTitle(hwnd, L"");

            // 2. Menus
            HMENU hMenu = CreateMenu();
            
            HMENU hFile = CreatePopupMenu();
            AppendMenu(hFile, MF_STRING, ID_FILE_NEW, L"New\tCtrl+N");
            AppendMenu(hFile, MF_STRING, ID_FILE_OPEN, L"Open\tCtrl+O");
            AppendMenu(hFile, MF_STRING, ID_FILE_SAVE, L"Save\tCtrl+S");
            AppendMenu(hFile, MF_STRING, ID_FILE_SAVEAS, L"Save As...");
            AppendMenu(hFile, MF_SEPARATOR, 0, NULL);
            AppendMenu(hFile, MF_STRING, ID_FILE_EXIT, L"Exit");
            AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFile, L"File");

            HMENU hEditM = CreatePopupMenu();
            AppendMenu(hEditM, MF_STRING, ID_EDIT_UNDO, L"Undo\tCtrl+Z");
            AppendMenu(hEditM, MF_SEPARATOR, 0, NULL);
            AppendMenu(hEditM, MF_STRING, ID_EDIT_CUT, L"Cut\tCtrl+X");
            AppendMenu(hEditM, MF_STRING, ID_EDIT_COPY, L"Copy\tCtrl+C");
            AppendMenu(hEditM, MF_STRING, ID_EDIT_PASTE, L"Paste\tCtrl+V");
            AppendMenu(hEditM, MF_STRING, ID_EDIT_DELETE, L"Delete\tDel");
            AppendMenu(hEditM, MF_SEPARATOR, 0, NULL);
            AppendMenu(hEditM, MF_STRING, ID_EDIT_SELECTALL, L"Select All\tCtrl+A");
            AppendMenu(hEditM, MF_STRING, ID_EDIT_TIMEDATE, L"Time/Date\tF5");
            AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hEditM, L"Edit");

            HMENU hFormat = CreatePopupMenu();
            AppendMenu(hFormat, MF_STRING, ID_FORMAT_WORDWRAP, L"Word Wrap");
            AppendMenu(hFormat, MF_STRING, ID_FORMAT_FONT, L"Font...");
            AppendMenu(hFormat, MF_SEPARATOR, 0, NULL);
            AppendMenu(hFormat, MF_STRING, ID_FORMAT_FONT_INC, L"Increase Font\tCtrl +");
            AppendMenu(hFormat, MF_STRING, ID_FORMAT_FONT_DEC, L"Decrease Font\tCtrl -");
            AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFormat, L"Format");

            HMENU hTheme = CreatePopupMenu();
            AppendMenu(hTheme, MF_STRING, ID_THEME_YELLOW_BLACK, L"Yellow/Black");
            AppendMenu(hTheme, MF_STRING, ID_THEME_WHITE_PINK, L"White/Pink");
            AppendMenu(hTheme, MF_STRING, ID_THEME_BLACK_WHITE, L"Black/White");
            AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hTheme, L"Theme");

            // About Item directly in Menu Bar (No Dropdown)
            AppendMenu(hMenu, MF_STRING, ID_HELP_ABOUT, L"About");

            SetMenu(hwnd, hMenu);
        }
        break;

        case WM_SIZE: {
            RECT rc;
            GetClientRect(hwnd, &rc);
            SetWindowPos(hEdit, NULL, 0, 0, rc.right, rc.bottom, SWP_NOZORDER);
        }
        break;

        case WM_COMMAND: {
            switch(LOWORD(wParam)) {
                // File
                case ID_FILE_NEW: DoFileNew(hwnd); break;
                case ID_FILE_OPEN: DoFileOpen(hwnd); break;
                case ID_FILE_SAVE: DoFileSave(hwnd, FALSE); break;
                case ID_FILE_SAVEAS: DoFileSave(hwnd, TRUE); break;
                case ID_FILE_EXIT: SendMessage(hwnd, WM_CLOSE, 0, 0); break;

                // Edit
                case ID_EDIT_UNDO: SendMessage(hEdit, WM_UNDO, 0, 0); break;
                case ID_EDIT_CUT: SendMessage(hEdit, WM_CUT, 0, 0); break;
                case ID_EDIT_COPY: SendMessage(hEdit, WM_COPY, 0, 0); break;
                case ID_EDIT_PASTE: SendMessage(hEdit, WM_PASTE, 0, 0); break;
                case ID_EDIT_DELETE: SendMessage(hEdit, WM_CLEAR, 0, 0); break;
                case ID_EDIT_SELECTALL: SendMessage(hEdit, EM_SETSEL, 0, -1); break;
                case ID_EDIT_TIMEDATE: {
                    time_t now = time(0);
                    char* dt = ctime(&now);
                    // ctime has newline, remove it
                    if(dt) {
                        dt[strlen(dt)-1] = '\0';
                        SendMessageA(hEdit, EM_REPLACESEL, 0, (LPARAM)dt);
                    }
                } break;

                // Format
                case ID_FORMAT_WORDWRAP: ToggleWordWrap(hwnd); break;
                case ID_FORMAT_FONT: DoChooseFont(hwnd); break;
                case ID_FORMAT_FONT_INC: DoFontResize(hwnd, 2); break;
                case ID_FORMAT_FONT_DEC: DoFontResize(hwnd, -2); break;

                // Themes
                case ID_THEME_YELLOW_BLACK: SetTheme(hwnd, RGB(0,0,0), RGB(255, 255, 0)); break;
                case ID_THEME_WHITE_PINK: SetTheme(hwnd, RGB(255, 105, 180), RGB(255, 255, 255)); break;
                case ID_THEME_BLACK_WHITE: SetTheme(hwnd, RGB(255, 255, 255), RGB(0, 0, 0)); break;

                // About
                case ID_HELP_ABOUT: {
                    std::wstring msg = L"Notepad Clone v";
                    msg += VERSION_STR;
                    msg += L"\nCreated by Avantika\n\nA simple, fast, and classic text editor.";
                    MessageBox(hwnd, msg.c_str(), L"About", MB_OK | MB_ICONINFORMATION);
                } break;
            }
        }
        break;
        
        case WM_CTLCOLOREDIT: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, g_textColor);
            SetBkColor(hdc, g_bkColor);
            return (LRESULT)g_hbrRef;
        }

        case WM_CLOSE: DestroyWindow(hwnd); break;
        case WM_DESTROY: 
            if (hFont) DeleteObject(hFont);
            if (g_hbrRef) DeleteObject(g_hbrRef);
            PostQuitMessage(0); 
        break;
        default: return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    const wchar_t g_szCls[] = L"NotepadClass";
    WNDCLASSEX wc = {0};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);
    wc.lpszClassName = g_szCls;
    if(!RegisterClassEx(&wc)) return 0;

    HWND hwnd = CreateWindowEx(0, g_szCls, APP_TITLE, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 800, 600, NULL, NULL, hInstance, NULL);

    if(!hwnd) return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    // Accelerator Table
    // Since we don't have a resource file, we can create one manually or just rely on Ctrl+Key handling in Edit control
    // But for File Open (Ctrl+O) etc., we need an accelerator table.
    // Let's create it programmatically for simplicity.
    ACCEL acc[10]; 
    int c = 0;
    acc[c].fVirt = FVIRTKEY | FCONTROL; acc[c].key = 'N'; acc[c].cmd = ID_FILE_NEW; c++;
    acc[c].fVirt = FVIRTKEY | FCONTROL; acc[c].key = 'O'; acc[c].cmd = ID_FILE_OPEN; c++;
    acc[c].fVirt = FVIRTKEY | FCONTROL; acc[c].key = 'S'; acc[c].cmd = ID_FILE_SAVE; c++;
    acc[c].fVirt = FVIRTKEY | FCONTROL; acc[c].key = 'A'; acc[c].cmd = ID_EDIT_SELECTALL; c++;
    acc[c].fVirt = FVIRTKEY | FCONTROL; acc[c].key = 'Z'; acc[c].cmd = ID_EDIT_UNDO; c++;
    acc[c].fVirt = FVIRTKEY;            acc[c].key = VK_F5; acc[c].cmd = ID_EDIT_TIMEDATE; c++;
    
    // Zoom Accelerators (Standard Plus/Minus and Numpad Plus/Minus)
    // VK_OEM_PLUS = 0xBB, VK_OEM_MINUS = 0xBD
    acc[c].fVirt = FVIRTKEY | FCONTROL; acc[c].key = 0xBB; acc[c].cmd = ID_FORMAT_FONT_INC; c++; // Ctrl +
    acc[c].fVirt = FVIRTKEY | FCONTROL; acc[c].key = 0xBD; acc[c].cmd = ID_FORMAT_FONT_DEC; c++; // Ctrl -
    acc[c].fVirt = FVIRTKEY | FCONTROL; acc[c].key = VK_ADD; acc[c].cmd = ID_FORMAT_FONT_INC; c++; // Ctrl Numpad+
    acc[c].fVirt = FVIRTKEY | FCONTROL; acc[c].key = VK_SUBTRACT; acc[c].cmd = ID_FORMAT_FONT_DEC; c++; // Ctrl Numpad-
    
    HACCEL hAccel = CreateAcceleratorTable(acc, c);

    MSG Msg;
    while(GetMessage(&Msg, NULL, 0, 0) > 0) {
        if (!TranslateAccelerator(hwnd, hAccel, &Msg)) {
            TranslateMessage(&Msg);
            DispatchMessage(&Msg);
        }
    }
    DestroyAcceleratorTable(hAccel);
    return Msg.wParam;
}
