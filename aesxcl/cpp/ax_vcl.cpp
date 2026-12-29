// AESXCL for C++ (A4): the run time of aesxcl.hpp -- the objects of the controls, members by name, events, form files,
// the application.
// SPDX-License-Identifier: GPL-2.0-or-later
#include "aesxcl.hpp"
#include <cctype>
#include <cmath>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#elif defined(__linux__)
#include <unistd.h>
#endif

// ---- String ----------------------------------------------------------------------------------------------------

String::String(double v)
{
    char b[64];
    std::snprintf(b, sizeof(b), "%.15g", v);
    assign(b);
}

int String::ToInt() const { return (int)std::strtol(c_str(), nullptr, 0); }

int String::ToIntDef(int def) const
{
    char *end;
    long v = std::strtol(c_str(), &end, 0);
    return end == c_str() || *end ? def : (int)v;
}

double String::ToDouble() const { return std::strtod(c_str(), nullptr); }

String String::UpperCase() const
{
    String r(*this);
    for (auto &ch : r)
        ch = (char)std::toupper((unsigned char)ch);
    return r;
}

String String::LowerCase() const
{
    String r(*this);
    for (auto &ch : r)
        ch = (char)std::tolower((unsigned char)ch);
    return r;
}

String String::TrimLeft() const
{
    size_t i = 0;
    while (i < size() && (unsigned char)at(i) <= ' ')
        i++;
    return String(substr(i));
}

String String::TrimRight() const
{
    size_t n = size();
    while (n && (unsigned char)at(n - 1) <= ' ')
        n--;
    return String(substr(0, n));
}

String String::Trim() const { return TrimLeft().TrimRight(); }

String &String::sprintf(const char *fmt, ...)
{
    char b[4096];
    va_list a;
    va_start(a, fmt);
    std::vsnprintf(b, sizeof(b), fmt, a);
    va_end(a);
    assign(b);
    return *this;
}

String &String::cat_sprintf(const char *fmt, ...)
{
    char b[4096];
    va_list a;
    va_start(a, fmt);
    std::vsnprintf(b, sizeof(b), fmt, a);
    va_end(a);
    append(b);
    return *this;
}

String IntToStr(long long v) { return String(std::to_string(v)); }
String FloatToStr(double v) { return String(v); }
int StrToInt(const String &s) { return s.ToInt(); }
int StrToIntDef(const String &s, int def) { return s.ToIntDef(def); }
double StrToFloat(const String &s) { return s.ToDouble(); }
String UpperCase(const String &s) { return s.UpperCase(); }
String LowerCase(const String &s) { return s.LowerCase(); }
String Trim(const String &s) { return s.Trim(); }

String Format(const char *fmt, ...)
{
    char b[4096];
    va_list a;
    va_start(a, fmt);
    std::vsnprintf(b, sizeof(b), fmt, a);
    va_end(a);
    return String(b);
}

// ---- the objects of the controls ------------------------------------------------------------------------------

static std::map<AxControl *, TComponent *> &registry()
{
    static auto *r = new std::map<AxControl *, TComponent *>;  // (never freed: Application's end still needs it)
    return *r;
}

static void freed(AxControl *c)            // the core frees a control: its object no longer has it
{
    auto it = registry().find(c);
    if (it != registry().end()) {
        TComponent *o = it->second;
        registry().erase(it);
        o->AxLost();
    }
}

TComponent *TComponent::Of(AxControl *c)
{
    auto it = registry().find(c);
    return it == registry().end() ? nullptr : it->second;
}

void TComponent::AxLost() { FAx = nullptr; }

void TComponent::Adopt(AxControl *c)
{
    static bool hooked;
    if (!hooked) {
        ax_on_free(freed);
        hooked = true;
    }
    FAx = c;
    if (c)
        registry()[c] = this;
}

AxControl *TComponent::ContainerFor(TComponent *owner)
{
    AxControl *c = owner ? owner->FAx : nullptr;
    if (c) {
        AxKind k = ax_kind(c);
        if (k == AX_FORM || k == AX_PANEL || k == AX_GROUPBOX || k == AX_TABSHEET || k == AX_TOOLBAR || k == AX_TABCONTROL)
            return c;
        return ax_form_of(c);
    }
    if (ax_main_form())
        return ax_main_form();
    static AxControl *limbo;                 // (no form yet: its components wait here for their Parent)
    if (!limbo)
        limbo = ax_create(AX_FORM, nullptr, "AxLimbo");
    return limbo;
}

TComponent::TComponent(TComponent *AOwner) : FOwner(AOwner)
{
    if (AOwner)
        AOwner->FComponents.push_back(this);
}

TComponent::TComponent(TComponent *AOwner, const char *vclClass) : TComponent(AOwner)
{
    Adopt(ax_create_component(vclClass, ContainerFor(AOwner), ""));
}

TComponent::TComponent(TComponent *AOwner, AxControl *existing) : TComponent(AOwner)
{
    Adopt(existing);
}

TComponent::~TComponent()
{
    for (size_t i = FComponents.size(); i-- > 0;) {     // what it owns, the last made first
        TComponent *c = FComponents[i];
        c->FOwner = nullptr;
        delete c;
    }
    if (FOwner) {
        auto &v = FOwner->FComponents;
        for (size_t i = 0; i < v.size(); i++)
            if (v[i] == this) {
                v.erase(v.begin() + (long)i);
                break;
            }
    }
    if (FAx) {
        AxControl *c = FAx;
        registry().erase(c);
        FAx = nullptr;
        ax_free(c);
    }
}

TComponent *TComponent::FindComponent(const String &name)
{
    for (TComponent *c : FComponents)
        if (c->FAx && name == ax_name(c->FAx))
            return c;
    return nullptr;
}

// ---- members by name ------------------------------------------------------------------------------------------

String TComponent::GetStr(const char *m, const AxValue *a, int na)
{
    AxValue v = {};
    if (!FAx || ax_member_get(FAx, m, a, na, &v) < 0)
        return String();
    switch (v.type) {
    case AXV_STR: return String(v.s ? v.s : "");
    case AXV_REAL: return String(v.r);
    case AXV_BOOL: return v.i ? "True" : "False";
    default: return IntToStr(v.i);
    }
}

void TComponent::SetStr(const char *m, const String &s, const AxValue *a, int na)
{
    AxValue v = V(s);
    if (FAx)
        ax_member_set(FAx, m, a, na, &v);
}

long long TComponent::GetInt(const char *m, const AxValue *a, int na)
{
    AxValue v = {};
    if (!FAx || ax_member_get(FAx, m, a, na, &v) < 0)
        return 0;
    return v.type == AXV_STR && v.s && (std::isdigit((unsigned char)v.s[0]) || v.s[0] == '-') ? std::strtoll(v.s, nullptr, 10)
         : v.type == AXV_REAL ? (long long)std::llround(v.r) : v.i;
}

void TComponent::SetInt(const char *m, long long i, const AxValue *a, int na)
{
    AxValue v = { AXV_INT, i, (double)i, nullptr };
    if (FAx)
        ax_member_set(FAx, m, a, na, &v);
}

double TComponent::GetReal(const char *m, const AxValue *a, int na)
{
    AxValue v = {};
    if (!FAx || ax_member_get(FAx, m, a, na, &v) < 0)
        return 0;
    return v.type == AXV_REAL ? v.r : v.type == AXV_STR && v.s ? std::strtod(v.s, nullptr) : (double)v.i;
}

void TComponent::SetReal(const char *m, double r, const AxValue *a, int na)
{
    AxValue v = V(r);
    if (FAx)
        ax_member_set(FAx, m, a, na, &v);
}

void TComponent::SetBool(const char *m, bool b, const AxValue *a, int na)
{
    AxValue v = V(b);
    if (FAx)
        ax_member_set(FAx, m, a, na, &v);
}

AxValue TComponent::Call(const char *m, const AxValue *a, int na)
{
    AxValue v = {};
    if (FAx)
        ax_member_call(FAx, m, a, na, &v);
    return v;
}

TSubObject *TComponent::Sub(const char *prefix)
{
    auto &p = FSubs[prefix];
    if (!p)
        p.reset(new TSubObject(this, prefix));
    return p.get();
}

TStrings *TComponent::List(const char *member)
{
    auto &p = FLists[member];
    if (!p)
        p.reset(new TStrings(this, member));
    return p.get();
}

// ---- a component's parts: Font, Pen, Brush... ----------------------------------------------------------------

TColor TSubObject::GetColor() { return (TColor)o->GetInt((pre + ".Color").c_str()); }
void TSubObject::SetColor(TColor v) { o->SetInt((pre + ".Color").c_str(), v); }
double TSubObject::GetSize() { return o->GetReal((pre + ".Size").c_str()); }
void TSubObject::SetSize(double v) { o->SetReal((pre + ".Size").c_str(), v); }
bool TSubObject::GetFlag(const char *n) { return o->GetBool((pre + "." + n).c_str()); }
void TSubObject::SetFlag(const char *n, bool v) { o->SetBool((pre + "." + n).c_str(), v); }
String TSubObject::GetText(const char *n) { return o->GetStr((pre + "." + n).c_str()); }
void TSubObject::SetText(const char *n, const String &v) { o->SetStr((pre + "." + n).c_str(), v); }
double TSubObject::GetWidth() { return o->GetReal((pre + ".Width").c_str()); }
void TSubObject::SetWidth(double v) { o->SetReal((pre + ".Width").c_str(), v); }
TSubObject *TSubObject::GetFont() { return o->Sub((pre + ".Font").c_str()); }

TFontStyles TSubObject::GetStyle()
{
    TFontStyles s;
    if (GetBold()) s << fsBold;
    if (GetItalic()) s << fsItalic;
    if (GetUnderline()) s << fsUnderline;
    if (GetStrikeOut()) s << fsStrikeOut;
    return s;
}

void TSubObject::SetStyle(TFontStyles s)
{
    SetBold(s.Contains(fsBold));
    SetItalic(s.Contains(fsItalic));
    SetUnderline(s.Contains(fsUnderline));
    SetStrikeOut(s.Contains(fsStrikeOut));
}

// ---- TStrings: a list's items through AESXCL's list calls, others' through their member's lines ---------------

static bool direct_items(AxControl *c, const String &name)
{
    if (!c || !(name == "Items" || name == "Lines" || name == "Tabs"))
        return false;
    AxKind k = ax_kind(c);
    if (k == AX_GROUPBOX)                   // (a radio group: its member's lines, its radios made of them)
        return false;
    return k == AX_LISTBOX || k == AX_CHECKLISTBOX || k == AX_COMBOBOX || k == AX_COLORBOX || k == AX_MEMO ||
           k == AX_TABCONTROL || k == AX_LISTVIEW;
}

std::vector<String> TStrings::all()
{
    std::vector<String> v;
    String t = o->GetStr(name.c_str());
    size_t p = 0;
    while (p < t.size()) {
        size_t e = t.find('\n', p);
        if (e == std::string::npos)
            e = t.size();
        v.push_back(String(t.substr(p, e - p)));
        p = e + 1;
    }
    return v;
}

void TStrings::put(const std::vector<String> &v)
{
    String t;
    for (size_t i = 0; i < v.size(); i++)
        t += (i ? "\n" : "") + v[i];
    o->SetStr(name.c_str(), t);
}

int TStrings::Add(const String &s)
{
    if (direct_items(o->FAx, name))
        return ax_items_add(o->FAx, s.c_str());
    auto v = all();
    v.push_back(s);
    put(v);
    return (int)v.size() - 1;
}

void TStrings::Insert(int i, const String &s)
{
    if (direct_items(o->FAx, name)) {
        ax_items_insert(o->FAx, i, s.c_str());
        return;
    }
    auto v = all();
    if (i >= 0 && (size_t)i <= v.size())
        v.insert(v.begin() + i, s), put(v);
}

void TStrings::Delete(int i)
{
    if (direct_items(o->FAx, name)) {
        ax_items_delete(o->FAx, i);
        return;
    }
    auto v = all();
    if (i >= 0 && (size_t)i < v.size())
        v.erase(v.begin() + i), put(v);
}

void TStrings::Clear()
{
    if (direct_items(o->FAx, name))
        ax_items_clear(o->FAx);
    else
        put({});
}

int TStrings::IndexOf(const String &s)
{
    if (direct_items(o->FAx, name))
        return ax_items_index_of(o->FAx, s.c_str());
    auto v = all();
    for (size_t i = 0; i < v.size(); i++)
        if (v[i] == s)
            return (int)i;
    return -1;
}

int TStrings::GetCount() { return direct_items(o->FAx, name) ? ax_items_count(o->FAx) : (int)all().size(); }

String TStrings::GetString(int i)
{
    if (direct_items(o->FAx, name))
        return i >= 0 && i < ax_items_count(o->FAx) ? String(ax_item(o->FAx, i)) : String();
    auto v = all();
    return i >= 0 && (size_t)i < v.size() ? v[(size_t)i] : String();
}

void TStrings::PutString(int i, const String &s)
{
    if (direct_items(o->FAx, name)) {
        ax_set_item(o->FAx, i, s.c_str());
        return;
    }
    auto v = all();
    if (i >= 0 && (size_t)i < v.size())
        v[(size_t)i] = s, put(v);
}

String TStrings::GetText()
{
    if (direct_items(o->FAx, name) && ax_kind(o->FAx) != AX_MEMO) {
        String t;
        for (int i = 0; i < ax_items_count(o->FAx); i++)
            t += String(ax_item(o->FAx, i)) + "\n";
        return t;
    }
    return o->GetStr(direct_items(o->FAx, name) ? "Text" : name.c_str());
}

void TStrings::SetText(const String &s)
{
    if (direct_items(o->FAx, name)) {
        if (ax_kind(o->FAx) == AX_MEMO)
            ax_set_text(o->FAx, s.c_str());
        else
            ax_set_items_text(o->FAx, s.c_str());
    } else
        o->SetStr(name.c_str(), s);
}

// ---- events ----------------------------------------------------------------------------------------------------

static TShiftState shift_of(unsigned ks)
{
    TShiftState s;
    if (ks & AX_SSSHIFT) s << ssShift;
    if (ks & AX_SSCTRL) s << ssCtrl;
    if (ks & AX_SSALT) s << ssAlt;
    return s;
}

namespace {
struct SlotRef {                            // (what the C API's data points to: the slot in its component's map)
    TComponent *self;
    const char *name;
};
}

static void t_notify(AxControl *, void *d) { auto *s = (SlotRef *)d; s->self->FireEvent(s->name, nullptr); }
static void t_keypress(AxControl *, uint32_t *key, void *d) { auto *s = (SlotRef *)d; s->self->FireEvent(s->name, key); }
static void t_key(AxControl *, uint16_t *key, unsigned shift, void *d)
{
    auto *s = (SlotRef *)d;
    struct { uint16_t *k; unsigned sh; } a = { key, shift };
    s->self->FireEvent(s->name, &a);
}
static void t_close(AxControl *, int *v, void *d) { auto *s = (SlotRef *)d; s->self->FireEvent(s->name, v); }
static void t_drawcell(AxControl *, int col, int row, int x1, int y1, int x2, int y2, int state, void *d)
{
    auto *s = (SlotRef *)d;
    int a[7] = { col, row, x1, y1, x2, y2, state };
    s->self->FireEvent(s->name, a);
}
static void t_mouse(AxControl *, int button, unsigned shift, int x, int y, void *d)
{
    auto *s = (SlotRef *)d;
    int a[4] = { button, (int)shift, x, y };
    s->self->FireEvent(s->name, a);
}

bool TComponent::SetEvent(const char *name, const AxAnyEvent &e)
{
    Slot &s = FEvents[name];
    s.self = this, s.name = name, s.e = e;
    static auto *refs = new std::map<std::pair<TComponent *, std::string>, SlotRef>;   // stable addresses for C
    SlotRef &r = (*refs)[{ this, s.name }];
    r.self = this, r.name = s.name.c_str();
    void (*fn)(void) = nullptr;
    switch (e.kind) {
    case 0: fn = (void (*)(void))t_notify; break;
    case 1: fn = (void (*)(void))t_keypress; break;
    case 2: fn = (void (*)(void))t_key; break;
    case 3: case 4: fn = (void (*)(void))t_mouse; break;
    case 5: case 6: fn = (void (*)(void))t_close; break;
    case 7: fn = (void (*)(void))t_drawcell; break;
    }
    return FAx && ax_on_event(FAx, name, fn, &r);    // (OnCreate: none of the C API's; the form fires it)
}

void TComponent::FireEvent(const char *name, void *args)
{
    auto it = FEvents.find(name);
    if (it == FEvents.end())
        return;
    AxAnyEvent &e = it->second.e;
    switch (e.kind) {
    case 0:
        if (e.notify) e.notify(this);
        break;
    case 1:
        if (e.keypress && args) {
            uint32_t *k = (uint32_t *)args;
            WideChar c = (WideChar)*k;
            e.keypress(this, c);
            *k = (uint32_t)c;
        }
        break;
    case 2:
        if (e.key && args) {
            struct A { uint16_t *k; unsigned sh; } *a = (A *)args;
            Word k = *a->k;
            e.key(this, k, shift_of(a->sh));
            *a->k = k;
        }
        break;
    case 3:
        if (e.mouse && args) {
            int *a = (int *)args;
            e.mouse(this, (TMouseButton)a[0], shift_of((unsigned)a[1]), a[2], a[3]);
        }
        break;
    case 4:
        if (e.mousemove && args) {
            int *a = (int *)args;
            e.mousemove(this, shift_of((unsigned)a[1]), a[2], a[3]);
        }
        break;
    case 5:
        if (e.close && args) {
            TCloseAction a = (TCloseAction)*(int *)args;
            e.close(this, a);
            *(int *)args = a;
        }
        break;
    case 6:
        if (e.closequery && args) {
            bool b = *(int *)args != 0;
            e.closequery(this, b);
            *(int *)args = b;
        }
        break;
    case 7:
        if (e.drawcell && args) {
            int *a = (int *)args;
            TRect r(a[2], a[3], a[4], a[5]);
            TGridDrawState st;
            if (a[6] & AX_GDSELECTED) st << gdSelected;
            if (a[6] & AX_GDFOCUSED) st << gdFocused;
            if (a[6] & AX_GDFIXED) st << gdFixed;
            e.drawcell(this, a[0], a[1], r, st);
        }
        break;
    }
}

// ---- controls, forms -----------------------------------------------------------------------------------------------

TWinControl *TControl::GetParent() { return FAx ? dynamic_cast<TWinControl *>(Of(ax_parent(FAx))) : nullptr; }
void TControl::SetParent(TWinControl *p) { if (FAx && p && p->Ax()) ax_set_parent(FAx, p->Ax()); }

static std::map<TComponent *, TComponent *> &links()   // (a control's PopupMenu, a form's Menu: not read back from C)
{
    static auto *l = new std::map<TComponent *, TComponent *>;
    return *l;
}

TPopupMenu *TControl::GetPopupMenu() { return (TPopupMenu *)links()[this]; }

void TControl::SetPopupMenu(TPopupMenu *m)
{
    links()[this] = (TComponent *)m;
    ax_set_popup_menu(FAx, m ? ((TComponent *)m)->Ax() : nullptr);
}

int TWinControl::GetControlCount()
{
    int n = 0;
    for (int i = 0; FAx && i < ax_count(FAx); i++)
        if (ax_kind(ax_control(FAx, i)) < AX_TIMER)
            n++;
    return n;
}

TControl *TWinControl::GetControl(int i)
{
    for (int k = 0; FAx && k < ax_count(FAx); k++) {
        AxControl *c = ax_control(FAx, k);
        if (ax_kind(c) < AX_TIMER && i-- == 0)
            return dynamic_cast<TControl *>(Of(c));
    }
    return nullptr;
}

TForm::TForm(TComponent *AOwner) : TWinControl(AOwner)
{
    Adopt(ax_create(AX_FORM, nullptr, ""));
}

TMainMenu *TForm::GetMenu() { return (TMainMenu *)links()[this]; }

void TForm::SetMenu(TMainMenu *m)
{
    links()[this] = (TComponent *)m;
    ax_set_menu(FAx, m ? ((TComponent *)m)->Ax() : nullptr);
}

TForm *TForm::GetMDIChild(int i) { return dynamic_cast<TForm *>(Of(ax_mdi_child(FAx, i))); }
TForm *TForm::GetActiveMDIChild() { return dynamic_cast<TForm *>(Of(ax_mdi_active(FAx))); }
TMenuItem *TForm::GetWindowMenu() { return dynamic_cast<TMenuItem *>(Of(ax_window_menu(FAx))); }
void TForm::SetWindowMenu(TMenuItem *m) { ax_set_window_menu(FAx, m ? ((TComponent *)m)->Ax() : nullptr); }
TWinControl *TForm::GetActiveControl() { return dynamic_cast<TWinControl *>(Of(ax_active_control(FAx))); }
void TForm::SetActiveControl(TWinControl *c) { if (c) c->SetFocus(); }
void TForm::Release() { Close(); }

// the objects of a form file's controls (made by their classes, generated: AxMake), owned by the form
static void wrap_all(TComponent *form, AxControl *c)
{
    for (int i = 0; i < ax_count(c); i++) {
        AxControl *k = ax_control(c, i);
        if (!TComponent::Of(k))
            AxMake(ax_class_name(k), form, k);
        wrap_all(form, k);
    }
}

static String beside_program(const String &file)
{
#ifdef _WIN32
    char p[MAX_PATH];
    DWORD n = GetModuleFileNameA(nullptr, p, MAX_PATH);
    while (n && p[n - 1] != '\\' && p[n - 1] != '/')
        n--;
    return String(p, n) + file;
#elif defined(__linux__)
    char p[1024];                           // (A7a) GemX: the program's file's folder
    ssize_t n = readlink("/proc/self/exe", p, sizeof(p) - 1);
    while (n > 0 && p[n - 1] != '/')
        n--;
    return n > 0 ? String(p, (size_t)n) + file : file;
#else
    return file;
#endif
}

namespace {
struct Pending {
    AxControl *c;
    std::string event, handler;
};
}

bool TForm::LoadForm(TForm *self, const String &file)
{
    AxPublisher pub;
    self->AxPublish(pub);
    std::vector<Pending> pend;
    AxXfmBinder bind = [](AxControl *c, const char *ev, const char *h, void *d) {
        ((std::vector<Pending> *)d)->push_back({ c, ev, h });
    };
    if (!ax_form_load_xfm(FAx, file.c_str(), bind, &pend) &&
        !ax_form_load_xfm(FAx, beside_program(file).c_str(), bind, &pend))
        return false;
    wrap_all(this, FAx);
    for (auto &f : pub.fields) {
        AxControl *c = ax_find(FAx, f.first.c_str());
        f.second(c ? Of(c) : nullptr);
    }
    for (auto &p : pend) {
        TComponent *c = Of(p.c);
        auto h = pub.handlers.find(p.handler);
        if (c && h != pub.handlers.end())
            c->SetEvent(p.event.c_str(), h->second);
    }
    FireEvent("OnCreate", nullptr);         // (C++Builder: after its form file)
    return true;
}

// ---- the application ------------------------------------------------------------------------------------------

static TApplication g_app;
TApplication *Application = &g_app;

TApplication::~TApplication()
{
    while (!FComponents.empty())
        delete FComponents.back();
    ax_done();
}

void TApplication::Initialize() { ax_init(0, nullptr); }

void TApplication::CreateForm(const AxMetaClass &mc, void *ref)
{
    mc.make(this, ref);
    TForm *f = *(TForm **)ref;
    if (!FMain)
        FMain = f;
}

void TApplication::Run()
{
    if (FMain && FMain->Ax())
        ax_show(FMain->Ax());
    ax_run();
}

void TApplication::ShowException(Exception *e) { ShowMessage(e ? e->Message : String("Exception")); }


void ShowMessage(const String &msg) { ax_show_message(msg.c_str()); }

int MessageDlg(const String &msg, TMsgDlgType type, TMsgDlgButtons buttons, int help)
{
    (void)help;
    return ax_message_dlg(msg.c_str(), (int)type, (int)buttons.Bits());
}

bool InputQuery(const String &caption, const String &prompt, String &value)
{
    char b[4096];
    std::snprintf(b, sizeof(b), "%s", value.c_str());
    if (!ax_input_query(caption.c_str(), prompt.c_str(), b, sizeof(b)))
        return false;
    value = b;
    return true;
}

String InputBox(const String &caption, const String &prompt, const String &def)
{
    String v = def;
    return InputQuery(caption, prompt, v) ? v : def;
}
