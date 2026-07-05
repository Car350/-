#include <windows.h>
#include <mmsystem.h>
#include <commdlg.h>
#include <vector>
#include <string>

using namespace std;

#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "comdlg32.lib")

// 全局变量
HWND hListBox, hBtnAdd, hBtnPlay, hBtnPause, hBtnStop, hBtnPrev, hBtnNext;
HWND hStaticStatus, hStaticSong;
vector<wstring> playlist;
int currentIndex = -1;
bool isPlaying = false;
bool isPaused = false;

// 更新状态显示
void updateStatus(const wchar_t* text) {
    SetWindowTextW(hStaticStatus, text);
}

// 更新歌曲名
void updateSongName() {
    if (currentIndex >= 0 && currentIndex < (int)playlist.size()) {
        wstring name = L"当前: " + playlist[currentIndex];
        SetWindowTextW(hStaticSong, name.c_str());
    } else {
        SetWindowTextW(hStaticSong, L"当前: 无");
    }
}

// 添加歌曲
void addSong(HWND hwnd) {
    wchar_t filename[MAX_PATH] = {0};
    OPENFILENAMEW ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = L"WAV Files\0*.wav\0All Files\0*.*\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    
    if (GetOpenFileNameW(&ofn)) {
        playlist.push_back(filename);
        SendMessageW(hListBox, LB_ADDSTRING, 0, (LPARAM)filename);
        if (currentIndex == -1) {
            currentIndex = 0;
            SendMessageW(hListBox, LB_SETCURSEL, 0, 0);
        }
        updateStatus(L"已添加歌曲");
        updateSongName();
    }
}

// 播放
void play() {
    if (playlist.empty()) {
        updateStatus(L"列表为空!");
        return;
    }
    
    if (isPaused) {
        mciSendStringW(L"resume myMusic", NULL, 0, NULL);
        isPaused = false;
        isPlaying = true;
        updateStatus(L"继续播放");
        return;
    }
    
    mciSendStringW(L"close myMusic", NULL, 0, NULL);
    
    wstring cmd = L"open \"" + playlist[currentIndex] + L"\" type waveaudio alias myMusic";
    mciSendStringW(cmd.c_str(), NULL, 0, NULL);
    mciSendStringW(L"play myMusic", NULL, 0, NULL);
    
    isPlaying = true;
    isPaused = false;
    updateStatus(L"正在播放");
    updateSongName();
}

// 暂停
void pauseMusic() {
    if (!isPlaying) return;
    
    if (isPaused) {
        mciSendStringW(L"resume myMusic", NULL, 0, NULL);
        isPaused = false;
        updateStatus(L"继续播放");
    } else {
        mciSendStringW(L"pause myMusic", NULL, 0, NULL);
        isPaused = true;
        updateStatus(L"已暂停");
    }
}

// 停止
void stop() {
    mciSendStringW(L"stop myMusic", NULL, 0, NULL);
    mciSendStringW(L"close myMusic", NULL, 0, NULL);
    isPlaying = false;
    isPaused = false;
    updateStatus(L"已停止");
}

// 上一首
void prevSong() {
    if (playlist.empty()) return;
    stop();
    currentIndex = (currentIndex - 1 + playlist.size()) % playlist.size();
    SendMessageW(hListBox, LB_SETCURSEL, currentIndex, 0);
    play();
}

// 下一首
void nextSong() {
    if (playlist.empty()) return;
    stop();
    currentIndex = (currentIndex + 1) % playlist.size();
    SendMessageW(hListBox, LB_SETCURSEL, currentIndex, 0);
    play();
}

// 窗口过程函数
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            // 歌曲名显示
            hStaticSong = CreateWindowW(L"static", L"当前: 无",
                WS_VISIBLE | WS_CHILD | SS_CENTER,
                10, 10, 380, 25, hwnd, NULL, NULL, NULL);
            
            // 状态显示
            hStaticStatus = CreateWindowW(L"static", L"状态: 等待",
                WS_VISIBLE | WS_CHILD | SS_CENTER,
                10, 40, 380, 25, hwnd, NULL, NULL, NULL);
            
            // 播放列表
            hListBox = CreateWindowW(L"listbox", L"",
                WS_VISIBLE | WS_CHILD | WS_BORDER | LBS_NOTIFY | WS_VSCROLL,
                10, 75, 380, 200, hwnd, (HMENU)100, NULL, NULL);
            
            // 按钮
            hBtnAdd = CreateWindowW(L"button", L"添加",
                WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                10, 290, 60, 30, hwnd, (HMENU)1, NULL, NULL);
            
            hBtnPlay = CreateWindowW(L"button", L"播放",
                WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                80, 290, 60, 30, hwnd, (HMENU)2, NULL, NULL);
            
            hBtnPause = CreateWindowW(L"button", L"暂停",
                WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                150, 290, 60, 30, hwnd, (HMENU)3, NULL, NULL);
            
            hBtnStop = CreateWindowW(L"button", L"停止",
                WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                220, 290, 60, 30, hwnd, (HMENU)4, NULL, NULL);
            
            hBtnPrev = CreateWindowW(L"button", L"上一首",
                WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                290, 290, 60, 30, hwnd, (HMENU)5, NULL, NULL);
            
            hBtnNext = CreateWindowW(L"button", L"下一首",
                WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                360, 290, 60, 30, hwnd, (HMENU)6, NULL, NULL);
            
            return 0;
        }
        
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            switch (id) {
                case 1: addSong(hwnd); break;
                case 2: play(); break;
                case 3: pauseMusic(); break;
                case 4: stop(); break;
                case 5: prevSong(); break;
                case 6: nextSong(); break;
                case 100: // 列表框双击
                    if (HIWORD(wParam) == LBN_DBLCLK) {
                        currentIndex = SendMessageW(hListBox, LB_GETCURSEL, 0, 0);
                        stop();
                        play();
                    }
                    break;
            }
            return 0;
        }
        
        case WM_DESTROY:
            stop();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, 
                   LPWSTR lpCmdLine, int nCmdShow) {
    // 注册窗口类
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"MusicPlayer";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    RegisterClassW(&wc);
    
    // 创建窗口
    HWND hwnd = CreateWindowW(L"MusicPlayer", L"简易音乐播放器",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 420, 380,
        NULL, NULL, hInstance, NULL);
    
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);
    
    // 消息循环
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    
    return 0;
}
