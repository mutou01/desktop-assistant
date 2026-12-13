#include "controls.h"
#include <QThreadPool>
#include <QElapsedTimer>
#include <windows.h>
#include <dwmapi.h>
#include <uiautomation.h>

namespace Smart {
namespace {
QRect bounds(HWND w){
    RECT r{};
    if(FAILED(DwmGetWindowAttribute(w,DWMWA_EXTENDED_FRAME_BOUNDS,&r,sizeof(r))) && !GetWindowRect(w,&r))return {};
    return {r.left,r.top,r.right-r.left,r.bottom-r.top};
}
struct Enumeration {quintptr exclude; QList<Window> items;};
BOOL CALLBACK collect(HWND w,LPARAM param){
    auto &state=*reinterpret_cast<Enumeration*>(param);
    if(quintptr(w)==state.exclude || !IsWindowVisible(w) || IsIconic(w))return TRUE;
    DWORD cloaked=0;
    DwmGetWindowAttribute(w,DWMWA_CLOAKED,&cloaked,sizeof(cloaked));
    if(cloaked || (GetWindowLongPtrW(w,GWL_EXSTYLE)&WS_EX_TRANSPARENT))return TRUE;
    auto box=bounds(w);
    if(box.width()>2 && box.height()>2){
        POINT start{};RECT client{};
        QRect inside=box;
        if(GetClientRect(w,&client) && ClientToScreen(w,&start))
            inside=QRect(start.x,start.y,client.right,client.bottom).intersected(box);
        state.items.append(Window{quintptr(w),box,inside});
    }
    return TRUE;
}

template<class T> struct Com {
    T *ptr=nullptr;
    ~Com(){if(ptr)ptr->Release();}
    T *operator->() const{return ptr;}
};
// Only geometry and control roles are read. Never fetch text, values or images.
struct Walk {
    Query &query;
    QPoint point;
    QElapsedTimer clock;
    int budget=180;
    Com<IUIAutomationTreeWalker> walker;
    bool done()const{return query.cancel || budget<=0 || clock.elapsed()>300;}
    void visit(IUIAutomationElement *parent,int depth){
        if(done() || depth>18)return;
        Com<IUIAutomationElement> child;
        walker->GetFirstChildElement(parent,&child.ptr);
        while(child.ptr && !done()){
            --budget;
            RECT r{};
            if(SUCCEEDED(child->get_CurrentBoundingRectangle(&r))){
                QRect box(r.left,r.top,r.right-r.left,r.bottom-r.top);
                if(box.contains(point)){
                    CONTROLTYPEID type=0;
                    child->get_CurrentControlType(&type);
                    const bool main=type==UIA_ImageControlTypeId || type==UIA_TableControlTypeId || type==UIA_DataGridControlTypeId;
                    const bool panel=type==UIA_GroupControlTypeId || type==UIA_PaneControlTypeId || type==UIA_DocumentControlTypeId ||
                        type==UIA_ListControlTypeId || type==UIA_ListItemControlTypeId || (type==UIA_EditControlTypeId && box.height()>120);
                    if(type!=UIA_TextControlTypeId && box.width()>=12 && box.height()>=12)
                        query.controls.append(Control{box,!(main || panel) || box.width()<70 || box.height()<42,main});
                    if(main)return;
                    visit(child.ptr,depth+1);
                    if(done())return;
                }
            }
            IUIAutomationElement *next=nullptr;
            walker->GetNextSiblingElement(child.ptr,&next);
            child.ptr->Release();child.ptr=next;
        }
    }
    void run(Window w){
        clock.start();
        HWND hwnd=HWND(w.id);
        if(bounds(hwnd)!=w.bounds)return;
        Com<IUIAutomation2> api;
        if(FAILED(CoCreateInstance(__uuidof(CUIAutomation8),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&api.ptr))))return;
        api->put_ConnectionTimeout(120);api->put_TransactionTimeout(120);
        Com<IUIAutomationElement> root;
        if(FAILED(api->ElementFromHandle(hwnd,&root.ptr)) || !root.ptr || FAILED(api->get_ControlViewWalker(&walker.ptr)) || !walker.ptr)return;
        visit(root.ptr,0);
        if(bounds(hwnd)!=w.bounds || clock.elapsed()>375)query.controls.clear();
    }
};
}
QList<Window> windows(quintptr exclude){
    Enumeration state{exclude};EnumWindows(collect,LPARAM(&state));return state.items;
}
std::shared_ptr<Query> inspect(Window w,QPoint global){
    auto query=std::make_shared<Query>();
    QThreadPool::globalInstance()->start([query,w,global]{
        if(!query->cancel && SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED))){
            Walk{*query,global}.run(w);
            CoUninitialize();
        }
        query->ready=true;
    });
    return query;
}
void combine(QList<QRect> &levels,QRect &preferred,const QList<Control> &controls,QPoint origin,QPoint point){
    if(levels.isEmpty())return;
    const auto window=levels.last();
    for(auto &item:controls){
        auto box=item.bounds.translated(-origin).intersected(window);
        if(!box.contains(point) || box.width()<12 || box.height()<12)continue;
        int i=0;
        while(i<levels.size() && !levels[i].contains(box))++i;
        if(i==levels.size() || (i && !box.contains(levels[i-1])))continue;
        if(levels[i].width()-box.width()<8 && levels[i].height()-box.height()<8)continue;
        if(i && box.width()-levels[i-1].width()<8 && box.height()-levels[i-1].height()<8)continue;
        levels.insert(i,box);
        if(!item.secondary && (preferred.contains(box) || item.primary))preferred=box;
    }
}
}
