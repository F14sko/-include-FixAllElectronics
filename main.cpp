#define UNICODE
#define _UNICODE
#define NOMINMAX
#define _USE_MATH_DEFINES

#include <windows.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cwctype>
#include <locale>
#include <random>
#include <dwmapi.h>

#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "comctl32.lib")

using namespace std;

#define ID_INPUT        101
#define ID_FIX_BTN      102
#define ID_LANG_BTN     103
#define ID_DOWNLOAD_BTN 104
#define ID_PROGRESS     105
#define ID_STATUS       106
#define ID_TITLE        109
#define ID_RESULT       110
#define ID_GUIDE        111

#define BG_COLOR RGB(32,32,32)
#define BTN_COLOR RGB(70,90,200)
#define BTN_HOVER RGB(90,110,230)
#define TEXT_COLOR RGB(255,255,255)

HWND hInput,hFixBtn,hLangBtn,hDownloadBtn,hProgress,hStatus,hTitle,hResult,hGuide;
HFONT hFont,hTitleFont;
HBRUSH hTitleBrush;

int progress=0;
bool loading=false;
DWORD startTime=0;
int phraseTimer=0;
bool hit99=false;
DWORD timeAt99=0;

wstring ToLower(const wstring& input)
{
    wstring r=input;
    transform(r.begin(),r.end(),r.begin(),towlower);
    return r;
}

vector<wstring> devices={
    L"телефон",L"ноутбук",L"компьютер",L"планшет",L"телевизор",L"наушники",L"принтер", 
    L"тостер",L"микроволновка",L"холодильник",L"пылесос",L"кофемашина", 
    L"чайник",L"утюг",L"фен",L"консоль",L"роутер",
    L"стиральная машина",L"посудомоечная машина",L"колонка",L"монитор",L"камера",
    L"вебкамера",L"сканер",L"плоттер",L"геймпад",L"умные часы",
    L"phone",L"laptop",L"computer",L"tablet",L"tv",L"headphones",L"printer",
    L"toaster",L"microwave",L"fridge",L"vacuum",L"coffee machine", 
    L"kettle",L"iron",L"hair dryer",L"console",L"router"
    L"washing machine",L"dishwasher",L"speaker",L"monitor",L"camera",
    L"webcam",L"scanner",L"plotter",L"gamepad",L"smart watch"
};

vector<wstring> phrasesRU={
    L"Инициализация нано-ботов...",
    L"Анализ квантовых флуктуаций...",
    L"Ищу синюю изоленту...",
    L"Перезагрузка здравого смысла..."
};

vector<wstring> phrasesEN={
    L"Initializing nano-bots...",
    L"Analyzing quantum fluctuations...",
    L"Searching duct tape...",
    L"Rebooting common sense..."
};

struct Lang{
    const wchar_t* langBtn;
    const wchar_t* fixBtn;
    const wchar_t* downloadBtn;
    const wchar_t* analyzing;
    const wchar_t* done;
    const wchar_t* enterDevice;
    const wchar_t* notSupported;
    const wchar_t* iTried;
    const wchar_t* verdict;
};

Lang RU{L"EN",L"Починить",L"СКАЧАТЬ",L"Анализ...",L"ГОТОВО",L"Введите устройство!",L"Не поддерживается!",L"Я пытался...",L"ПРОБЛЕМА НЕ РЕШИМА"};
Lang EN{L"RU",L"Fix It",L"DOWNLOAD",L"Analyzing...",L"DONE",L"Enter device!",L"Not supported!",L"I tried...",L"UNFIXABLE"};

Lang* currentLang=&RU;

void UpdateGuideText()
{
    wchar_t buffer[256];
    GetWindowTextW(hInput,buffer,256);
    wstring device=buffer;

    if(device.empty()) return;

    wstring guide = (currentLang == &RU)
        ? L"Руководство как жить без " + device
        : L"Guide how to live without " + device;

    SetWindowTextW(hGuide,guide.c_str());
}

void Start(HWND hwnd)
{
    progress=0;
    loading=true;
    phraseTimer=0;
    startTime=GetTickCount();
    hit99=false;
    timeAt99=0;

    auto& arr=(currentLang==&RU)?phrasesRU:phrasesEN;
    SetWindowTextW(hStatus,arr[rand()%arr.size()].c_str());

    SetTimer(hwnd,1,30,NULL);
}

void DrawRoundedButton(LPDRAWITEMSTRUCT dis)
{
    HBRUSH bg=CreateSolidBrush(BG_COLOR);
    FillRect(dis->hDC,&dis->rcItem,bg);
    DeleteObject(bg);

    HBRUSH brush=CreateSolidBrush((dis->itemState & ODS_SELECTED)?BTN_HOVER:BTN_COLOR);
    HBRUSH old=(HBRUSH)SelectObject(dis->hDC,brush);

    RoundRect(dis->hDC,dis->rcItem.left,dis->rcItem.top,dis->rcItem.right,dis->rcItem.bottom,20,20);

    SelectObject(dis->hDC,old);
    DeleteObject(brush);

    SetBkMode(dis->hDC,TRANSPARENT);
    SetTextColor(dis->hDC,TEXT_COLOR);

    wchar_t text[100];
    GetWindowTextW(dis->hwndItem,text,100);

    DrawTextW(dis->hDC,text,-1,&dis->rcItem,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
}

int DrawTextBlock(HDC hdc, const wstring& text, RECT& rc);

bool NeedNewPage(int currentY, int pageBottom)
{
    return currentY > pageBottom - 200;
}

void CreatePDF()
{
    wchar_t buffer[256];
    GetWindowTextW(hInput, buffer, 256);
    wstring device = buffer;

    HDC hdc = CreateDC(L"WINSPOOL", L"Microsoft Print to PDF", NULL, NULL);
    if (!hdc) return;

    DOCINFOW di = { sizeof(di) };
    di.lpszDocName = L"Guide";

    StartDocW(hdc, &di);
    StartPage(hdc);

    int pageW = GetDeviceCaps(hdc, HORZRES);
    int pageH = GetDeviceCaps(hdc, VERTRES);

    int marginTop = 150;
    int marginBottom = pageH - 150;

    RECT rc;
    rc.left = 150;
    rc.right = pageW - 150;
    rc.top = 150;
    rc.bottom = pageH;

    HFONT hTitle = CreateFontW(300,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,5,0,L"Segoe UI");
    HFONT hSub   = CreateFontW(170,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,5,0,L"Segoe UI");
    HFONT hText  = CreateFontW(160,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,5,0,L"Segoe UI");

    SelectObject(hdc, hTitle);

    RECT titleRc = rc;

    DrawTextW(hdc,
        (currentLang==&RU)?L"РУКОВОДСТВО ВЫЖИВАНИЯ":L"SURVIVAL GUIDE",
        -1, &titleRc,
        DT_CENTER | DT_WORDBREAK | DT_CALCRECT);

    DrawTextW(hdc,
        (currentLang==&RU)?L"РУКОВОДСТВО ВЫЖИВАНИЯ":L"SURVIVAL GUIDE",
        -1, &titleRc,
        DT_CENTER | DT_WORDBREAK);

    rc.top = titleRc.bottom + 80;

    SelectObject(hdc, hSub);

    wstring subtitle =
        (currentLang==&RU)
        ? L"Как жить без: " + device + L" (инструкция для выживших)"
        : L"How to live without: " + device + L" (survival instructions for humans)";

    RECT subRc = rc;
    DrawTextW(hdc, subtitle.c_str(), -1, &subRc, DT_LEFT | DT_WORDBREAK | DT_CALCRECT);
    DrawTextW(hdc, subtitle.c_str(), -1, &subRc, DT_LEFT | DT_WORDBREAK);

    rc.top = subRc.bottom + 40;

    SelectObject(hdc, hText);

    wstring intro =
        (currentLang==&RU)
        ? L"Данный документ написан ведущими специалистами по выживанию без технологий (и одним человеком, который случайно удалил интернет). "
        L"Он не гарантирует успех, но гарантирует лёгкое чувство растерянности и экзистенциальный кризис."
        L"Интернет был удалён в целях повышения производительности реальности. "
        L"Пожалуйста, не пытайтесь его вернуть."
        : L"This document was written by survival experts (and someone who accidentally uninstalled the internet). "
        L"It guarantees confusion, mild panic, and existential awareness."
        L"The internet was removed to improve reality performance. "
        L"Please do not attempt to reinstall it.";

    RECT introRc = rc;
    DrawTextW(hdc, intro.c_str(), -1, &introRc, DT_LEFT | DT_WORDBREAK | DT_CALCRECT);
    DrawTextW(hdc, intro.c_str(), -1, &introRc, DT_LEFT | DT_WORDBREAK);

    rc.top = introRc.bottom + 40;

    wstring jokeBlock =
        (currentLang==&RU)
        ? L"Важно: длительное отсутствие устройства может привести к неожиданным эффектам: "
        L"вы можете начать думать, вспоминать пароли или даже разговаривать с людьми."
        L"Если это произошло — не переживайте, это временно."
        L"Если вы читаете это — значит устройство всё ещё не починилось."
        : L"Important: prolonged device absence may cause side effects: "
        L"thinking, remembering passwords, or even talking to people."
        L"If this happens — don't worry, it's temporary."
        L"If you're reading this — the device is still broken.";

    RECT jokeRc = rc;

    DrawTextW(hdc, jokeBlock.c_str(), -1, &jokeRc,
        DT_LEFT | DT_WORDBREAK | DT_CALCRECT);

    DrawTextW(hdc, jokeBlock.c_str(), -1, &jokeRc,
        DT_LEFT | DT_WORDBREAK);

    rc.top = jokeRc.bottom + 40;

    vector<wstring> tipsRU = {
        L"Примите ситуацию спокойно. Паника уже занята другими людьми.",
        L"Сконцентрируйтесь на реальности. Она всё ещё работает.",
        L"Человек адаптируется ко всему. Даже к отсутствию Wi-Fi.",
        L"Это временное состояние. Как и ваши обещания начать новую жизнь с понедельника.",
        L"Вы справитесь. Возможно. Скорее всего. Ну, удачи.",

        L"Не пытайтесь сразу всё исправить — это ухудшает ситуацию.",
        L"Глубокий вдох помогает только тем, у кого он есть.",
        L"Если ничего не помогает — подождите. Иногда само ломается и чинится.",
        L"Технологии ушли, но вы остались. Уже достижение.",
        L"Попробуйте перезапустить реальность. Иногда помогает.",
        L"Отсутствие устройства — это шанс вспомнить, как выглядит потолок.",
        L"Не доверяйте мыслям без интернета. Они слишком честные.",
        L"Если стало скучно — значит вы живёте правильно.",
        L"Смирение загружается быстрее, чем обновления системы.",
        L"Всё под контролем. Просто не вашим."
    };

    vector<wstring> tipsEN = {
        L"Accept calmly. Panic is already booked.",
        L"Focus on reality. It is still functioning.",
        L"Humans adapt to everything. Even no Wi-Fi.",
        L"This is temporary. Like your motivation.",
        L"You will manage. Probably. Maybe. Good luck.",

        L"Do not try to fix everything at once — it makes it worse.",
        L"Deep breathing only helps those who still have hope.",
        L"If nothing works, wait. Sometimes it fixes itself.",
        L"Technology is gone, but you are still here. Progress.",
        L"Try restarting reality. Works sometimes.",
        L"No device means you finally see your ceiling.",
        L"Do not trust thoughts without internet. They are too honest.",
        L"If you're bored, you're probably doing life right.",
        L"Acceptance loads faster than system updates.",
        L"Everything is under control. Just not yours."
    };

    auto tips = (currentLang==&RU) ? tipsRU : tipsEN;

    auto NewPage = [&]() {
        EndPage(hdc);
        StartPage(hdc);

        rc.top = marginTop;
    };

    for (auto &t : tips)
    {
        if (NeedNewPage(rc.top, marginBottom))
            NewPage();

        int h = DrawTextBlock(hdc, L"• " + t, rc);
        rc.top += h + 20;
    }
    rc.top += 60;

    wstring end =
        (currentLang==&RU)
        ? L"Заключение: проще купить новое устройство."
        : L"Conclusion: buy a new device.";

    if (NeedNewPage(rc.top, marginBottom))
        NewPage();

    DrawTextW(hdc, end.c_str(), -1, &rc, DT_LEFT);

    EndPage(hdc);
    EndDoc(hdc);

    DeleteObject(hTitle);
    DeleteObject(hSub);
    DeleteObject(hText);
    DeleteDC(hdc);
}

int DrawTextBlock(HDC hdc, const wstring& text, RECT& rc)
{
    RECT calc = rc;

    DrawTextW(hdc,
        text.c_str(),
        -1,
        &calc,
        DT_LEFT | DT_WORDBREAK | DT_CALCRECT);

    DrawTextW(hdc,
        text.c_str(),
        -1,
        &rc,
        DT_LEFT | DT_WORDBREAK);

    return calc.bottom - calc.top;
}

LRESULT CALLBACK WndProc(HWND hwnd,UINT msg,WPARAM wParam,LPARAM lParam)
{
    switch(msg)
    {
    case WM_CTLCOLORSTATIC:
    {
        HDC hdc = (HDC)wParam;
        HWND h = (HWND)lParam;

        SetTextColor(hdc, TEXT_COLOR);

        if (h == hTitle)
        {
            SetBkMode(hdc, TRANSPARENT);
            return (INT_PTR)GetStockObject(NULL_BRUSH);
        }

        SetBkColor(hdc, BG_COLOR);
        static HBRUSH bg = CreateSolidBrush(BG_COLOR);
        return (INT_PTR)bg;
    }
    case WM_CTLCOLOREDIT:
    {
        HDC hdc = (HDC)wParam;

        SetTextColor(hdc, RGB(255,255,255));
        SetBkColor(hdc, RGB(22,22,22));

        static HBRUSH hEditBrush = CreateSolidBrush(RGB(22,22,22));
        return (INT_PTR)hEditBrush;
    }

    case WM_DRAWITEM:
        DrawRoundedButton((LPDRAWITEMSTRUCT)lParam);
        return TRUE;

    case WM_SIZE:
    {
        RECT rc;
        GetClientRect(hwnd, &rc);
        int W = rc.right - rc.left;

        int CX = (W - 260) / 2;
        int CX_BIG = (W - 300) / 2;
        int btnW = 50;
        int btnH = 25;
        int margin = 10;

        MoveWindow(hLangBtn, rc.right - btnW - margin, margin, btnW, btnH, TRUE);
        MoveWindow(hTitle, CX_BIG, 40, 300, 30, TRUE);
        MoveWindow(hInput, CX, 95, 260, 25, TRUE);
        MoveWindow(hFixBtn, CX, 130, 260, 45, TRUE);
        MoveWindow(hProgress, CX, 190, 260, 18, TRUE);
        MoveWindow(hStatus, CX, 215, 260, 20, TRUE);
        MoveWindow(hResult, CX, 240, 260, 25, TRUE);
        MoveWindow(hGuide, CX, 265, 260, 25, TRUE);
        MoveWindow(hDownloadBtn, CX, 300, 260, 45, TRUE);

        break;
    }

    case WM_CREATE:
    {
        InitCommonControls();

        BOOL dark=TRUE;
        DwmSetWindowAttribute(hwnd,20,&dark,sizeof(dark));

        hFont=CreateFontW(20,0,0,0,FW_MEDIUM,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,5,0,L"Segoe UI");
        hTitleFont=CreateFontW(30,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,5,0,L"Segoe UI");

        hTitle=CreateWindowW(L"STATIC",L"FixAllElectronics",
            WS_CHILD|WS_VISIBLE|SS_CENTER,
            0,0,300,30,hwnd,NULL,NULL,NULL);

        SendMessage(hTitle,WM_SETFONT,(WPARAM)hTitleFont,TRUE);

        hInput=CreateWindowW(L"EDIT",L"",
            WS_CHILD|WS_VISIBLE|ES_LEFT|ES_AUTOHSCROLL,
            0,0,260,25,hwnd,(HMENU)ID_INPUT,NULL,NULL);

        SendMessageW(hInput, EM_SETCUEBANNER, TRUE, (LPARAM)L"Введите устройство");

        SetWindowLongPtr(hInput, GWL_EXSTYLE,
            GetWindowLongPtr(hInput, GWL_EXSTYLE) | WS_EX_CLIENTEDGE);

        SetWindowPos(hInput, NULL, 0,0,0,0,
            SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER);

        hFixBtn=CreateWindowW(L"BUTTON",L"Починить",
            WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,
            0,0,260,45,hwnd,(HMENU)ID_FIX_BTN,NULL,NULL);

        hLangBtn=CreateWindowW(L"BUTTON",L"EN",
            WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,
            0,10,50,25,hwnd,(HMENU)ID_LANG_BTN,NULL,NULL);

        hProgress=CreateWindowExW(0,PROGRESS_CLASSW,L"",
            WS_CHILD|WS_VISIBLE|PBS_SMOOTH,
            0,0,260,18,hwnd,(HMENU)ID_PROGRESS,NULL,NULL);

        SendMessage(hProgress,PBM_SETBARCOLOR,0,BTN_COLOR);

        hStatus=CreateWindowW(L"STATIC",L"",
            WS_CHILD|WS_VISIBLE|SS_CENTER,
            0,0,260,20,hwnd,(HMENU)ID_STATUS,NULL,NULL);

        hResult=CreateWindowW(L"STATIC",L"",
            WS_CHILD|SS_CENTER,
            0,0,260,25,hwnd,(HMENU)ID_RESULT,NULL,NULL);

        hGuide=CreateWindowW(L"STATIC",L"",
            WS_CHILD|SS_CENTER,
            0,0,260,25,hwnd,(HMENU)ID_GUIDE,NULL,NULL);

        hDownloadBtn=CreateWindowW(L"BUTTON",currentLang->downloadBtn,
            WS_CHILD|BS_OWNERDRAW,
            0,0,260,45,hwnd,(HMENU)ID_DOWNLOAD_BTN,NULL,NULL);

        ShowWindow(hDownloadBtn,SW_HIDE);

        SendMessage(hTitle,WM_SETFONT,(WPARAM)hTitleFont,TRUE);
        SendMessage(hInput,WM_SETFONT,(WPARAM)hFont,TRUE);
        SendMessage(hFixBtn,WM_SETFONT,(WPARAM)hFont,TRUE);
        SendMessage(hLangBtn,WM_SETFONT,(WPARAM)hFont,TRUE);
        SendMessage(hStatus,WM_SETFONT,(WPARAM)hFont,TRUE);
        SendMessage(hResult,WM_SETFONT,(WPARAM)hFont,TRUE);
        SendMessage(hGuide,WM_SETFONT,(WPARAM)hFont,TRUE);
        SendMessage(hDownloadBtn,WM_SETFONT,(WPARAM)hFont,TRUE);
        SendMessage(hwnd, WM_SIZE, 0, 0);

        break;
    }

    case WM_COMMAND:
        if(LOWORD(wParam)==ID_FIX_BTN)
        {
            wchar_t buffer[256];
            GetWindowTextW(hInput,buffer,256);
            wstring device=buffer;

            if(device.empty())
            {
                SetWindowTextW(hStatus,currentLang->enterDevice);
                SetWindowTextW(hResult,L"");
                SetWindowTextW(hGuide,L"");

                ShowWindow(hDownloadBtn,SW_HIDE);
                return 0;
            }

            device=ToLower(device);
            SetWindowTextW(hInput,device.c_str());

            bool found=false;
            for(auto& d:devices) if(d==device) found=true;

            if(!found)
            {
                SetWindowTextW(hStatus,currentLang->notSupported);
                return 0;
            }

            ShowWindow(hResult,SW_HIDE);
            ShowWindow(hGuide,SW_HIDE);
            ShowWindow(hDownloadBtn,SW_HIDE);

            Start(hwnd);
        }

        if(LOWORD(wParam)==ID_LANG_BTN)
        {
            currentLang=(currentLang==&RU)?&EN:&RU;

            SetWindowTextW(hLangBtn,currentLang->langBtn);
            SetWindowTextW(hFixBtn,currentLang->fixBtn);
            SetWindowTextW(hDownloadBtn,currentLang->downloadBtn);

            SetWindowTextW(hResult,currentLang->verdict);
            UpdateGuideText();

            if(!loading)
                SetWindowTextW(hStatus,currentLang->done);
        }

        if(LOWORD(wParam)==ID_DOWNLOAD_BTN)
        {
            CreatePDF();
        }

        break;

    case WM_TIMER:
    {
        if(!loading) break;

        phraseTimer++;
        if(phraseTimer>=100)
        {
            phraseTimer=0;
            auto& arr=(currentLang==&RU)?phrasesRU:phrasesEN;
            SetWindowTextW(hStatus,arr[rand()%arr.size()].c_str());
        }

        DWORD elapsed=GetTickCount()-startTime;
        int target=(elapsed*100)/10000;

        if(target>80) target+=2;

        int jitter=rand()%3;
        int newProgress=target+jitter;

        if(newProgress>progress) progress=newProgress;
        if(progress>100) progress=100;

        if(progress>=99 && !hit99)
        {
            hit99=true;
            timeAt99=GetTickCount();
            progress=99;
            SetWindowTextW(hStatus,currentLang->iTried);
        }

        if(hit99)
        {
            SendMessage(hProgress,PBM_SETPOS,99,0);
            if(GetTickCount()-timeAt99<1000) break;
        }

        SendMessage(hProgress,PBM_SETPOS,progress,0);

        if(progress>=100)
        {
            KillTimer(hwnd,1);
            loading=false;

            SetWindowTextW(hStatus,currentLang->done);
            SetWindowTextW(hResult,currentLang->verdict);
            UpdateGuideText();

            ShowWindow(hResult,SW_SHOW);
            ShowWindow(hGuide,SW_SHOW);
            ShowWindow(hDownloadBtn,SW_SHOW);
        }

        break;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    }

    return DefWindowProcW(hwnd,msg,wParam,lParam);
}

int WINAPI WinMain(HINSTANCE hInst,HINSTANCE,LPSTR,int nCmdShow)
{
    setlocale(LC_ALL,"Russian");

    WNDCLASSW wc={};
    wc.lpfnWndProc=WndProc;
    wc.hInstance=hInst;
    wc.lpszClassName=L"MyApp";
    wc.hbrBackground=CreateSolidBrush(BG_COLOR);

    srand(GetTickCount());

    RegisterClassW(&wc);

    HWND hwnd=CreateWindowW(
        L"MyApp",
        L"FixAllElectronics",
        WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,
        CW_USEDEFAULT,CW_USEDEFAULT,
        340,470,
        NULL,NULL,hInst,NULL);

    ShowWindow(hwnd,nCmdShow);

    MSG msg;
    while(GetMessage(&msg,NULL,0,0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
