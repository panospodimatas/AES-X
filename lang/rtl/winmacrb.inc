{ The common controls' macros as functions: their bodies
  Made by lang\tools\winunit\winunit.py from mingw-w64's headers (public domain, ZPL): not by hand. }

function Animate_Open(Wnd: HWND; ASzName: LPSTR): LRESULT;
begin
  Result := SendMessage(Wnd, ACM_OPEN, 0, LPARAM(ASzName));
end;

function Animate_Play(Wnd: HWND; AFrom: LongInt; ATo: LongInt; ARep: UINT): LRESULT;
begin
  Result := SendMessage(Wnd, ACM_PLAY, WPARAM(ARep), MAKELPARAM(AFrom, ATo));
end;

function Animate_Stop(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, ACM_STOP, 0, 0);
end;

function Animate_Close(Wnd: HWND): LRESULT;
begin
  Result := Animate_Open(Wnd, nil);
end;

function Animate_Seek(Wnd: HWND; AFrame: LongInt): LRESULT;
begin
  Result := Animate_Play(Wnd, AFrame, AFrame, 1);
end;

function PropSheet_AddPage(Wnd: HWND; AHpage: HPROPSHEETPAGE): LRESULT;
begin
  Result := SendMessage(Wnd, PSM_ADDPAGE, 0, LPARAM(AHpage));
end;

function PropSheet_Apply(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, PSM_APPLY, 0, 0);
end;

function PropSheet_CancelToClose(Wnd: HWND): LRESULT;
begin
  Result := Ord(PostMessage(Wnd, PSM_CANCELTOCLOSE, 0, 0));
end;

function PropSheet_Changed(Wnd: HWND; AHwnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, PSM_CHANGED, WPARAM(AHwnd), 0);
end;

function PropSheet_GetCurrentPageHwnd(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, PSM_GETCURRENTPAGEHWND, 0, 0);
end;

function PropSheet_GetTabControl(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, PSM_GETTABCONTROL, 0, 0);
end;

function PropSheet_IsDialogMessage(Wnd: HWND; APMsg: PMSG): LRESULT;
begin
  Result := SendMessage(Wnd, PSM_ISDIALOGMESSAGE, 0, LPARAM(APMsg));
end;

function PropSheet_PressButton(Wnd: HWND; AIButton: LongInt): LRESULT;
begin
  Result := Ord(PostMessage(Wnd, PSM_PRESSBUTTON, WPARAM(AIButton), 0));
end;

function PropSheet_QuerySiblings(Wnd: HWND; AWParam: LongInt; ALParam: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, PSM_QUERYSIBLINGS, WPARAM(AWParam), LPARAM(ALParam));
end;

function PropSheet_RebootSystem(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, PSM_REBOOTSYSTEM, 0, 0);
end;

function PropSheet_RemovePage(Wnd: HWND; AIndex: LongInt; AHpage: HPROPSHEETPAGE): LRESULT;
begin
  Result := SendMessage(Wnd, PSM_REMOVEPAGE, WPARAM(AIndex), LPARAM(AHpage));
end;

function PropSheet_RestartWindows(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, PSM_RESTARTWINDOWS, 0, 0);
end;

function PropSheet_SetCurSel(Wnd: HWND; AHpage: HPROPSHEETPAGE; AIndex: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, PSM_SETCURSEL, WPARAM(AIndex), LPARAM(AHpage));
end;

function PropSheet_SetCurSelByID(Wnd: HWND; AId: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, PSM_SETCURSELID, 0, LPARAM(AId));
end;

function PropSheet_SetFinishText(Wnd: HWND; ALpszText: LPSTR): LRESULT;
begin
  Result := SendMessage(Wnd, PSM_SETFINISHTEXT, 0, LPARAM(ALpszText));
end;

function PropSheet_SetTitle(Wnd: HWND; AWStyle: DWORD; ALpszText: LPCSTR): LRESULT;
begin
  Result := SendMessage(Wnd, PSM_SETTITLE, WPARAM(AWStyle), LPARAM(ALpszText));
end;

function PropSheet_SetWizButtons(Wnd: HWND; ADwFlags: DWORD): LRESULT;
begin
  Result := Ord(PostMessage(Wnd, PSM_SETWIZBUTTONS, 0, LPARAM(ADwFlags)));
end;

function PropSheet_UnChanged(Wnd: HWND; AHwnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, PSM_UNCHANGED, WPARAM(AHwnd), 0);
end;

function Header_DeleteItem(Wnd: HWND; AI: LongInt): BOOL;
begin
  Result := SendMessage(Wnd, HDM_DELETEITEM, WPARAM(AI), 0) <> 0;
end;

function Header_GetItem(Wnd: HWND; AI: LongInt; var APhdi: HD_ITEM): BOOL;
begin
  Result := SendMessage(Wnd, HDM_GETITEM, WPARAM(AI), LPARAM(@APhdi)) <> 0;
end;

function Header_GetItemCount(Wnd: HWND): LongInt;
begin
  Result := LongInt(SendMessage(Wnd, HDM_GETITEMCOUNT, 0, 0));
end;

function Header_InsertItem(Wnd: HWND; AI: LongInt; var APhdi: HD_ITEM): LongInt;
begin
  Result := LongInt(SendMessage(Wnd, HDM_INSERTITEM, WPARAM(AI), LPARAM(@APhdi)));
end;

function Header_Layout(Wnd: HWND; var APlayout: HD_LAYOUT): BOOL;
begin
  Result := SendMessage(Wnd, HDM_LAYOUT, 0, LPARAM(@APlayout)) <> 0;
end;

function Header_SetItem(Wnd: HWND; AI: LongInt; var APhdi: HD_ITEM): BOOL;
begin
  Result := SendMessage(Wnd, HDM_SETITEM, WPARAM(AI), LPARAM(@APhdi)) <> 0;
end;

function ListView_Arrange(Wnd: HWND; ACode: UINT): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_ARRANGE, WPARAM(ACode), 0);
end;

function ListView_CreateDragImage(Wnd: HWND; AI: LongInt; ALpptUpLeft: PPoint): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_CREATEDRAGIMAGE, WPARAM(AI), LPARAM(ALpptUpLeft));
end;

function ListView_DeleteAllItems(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_DELETEALLITEMS, 0, 0);
end;

function ListView_DeleteColumn(Wnd: HWND; AICol: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_DELETECOLUMN, WPARAM(AICol), 0);
end;

function ListView_DeleteItem(Wnd: HWND; AI: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_DELETEITEM, WPARAM(AI), 0);
end;

function ListView_EditLabel(Wnd: HWND; AI: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_EDITLABEL, WPARAM(AI), 0);
end;

function ListView_EnsureVisible(Wnd: HWND; AI: LongInt; AFPartialOK: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_ENSUREVISIBLE, WPARAM(AI), MAKELPARAM(AFPartialOK, 0));
end;

function ListView_FindItem(Wnd: HWND; AIStart: LongInt; var APlvfi: LV_FINDINFO): LongInt;
begin
  Result := LongInt(SendMessage(Wnd, LVM_FINDITEM, WPARAM(AIStart), LPARAM(@APlvfi)));
end;

function ListView_GetBkColor(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETBKCOLOR, 0, 0);
end;

function ListView_GetCallbackMask(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETCALLBACKMASK, 0, 0);
end;

function ListView_GetColumn(Wnd: HWND; AICol: LongInt; var APcol: LV_COLUMN): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETCOLUMN, WPARAM(AICol), LPARAM(@APcol));
end;

function ListView_GetColumnWidth(Wnd: HWND; AICol: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETCOLUMNWIDTH, WPARAM(AICol), 0);
end;

function ListView_GetCountPerPage(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETCOUNTPERPAGE, 0, 0);
end;

function ListView_GetEditControl(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETEDITCONTROL, 0, 0);
end;

function ListView_GetImageList(Wnd: HWND; AIImageList: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETIMAGELIST, WPARAM(AIImageList), 0);
end;

function ListView_GetISearchString(Wnd: HWND; ALpsz: LPSTR): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETISEARCHSTRING, 0, LPARAM(ALpsz));
end;

function ListView_GetItem(Wnd: HWND; var APitem: LV_ITEM): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETITEM, 0, LPARAM(@APitem));
end;

function ListView_GetItemCount(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETITEMCOUNT, 0, 0);
end;

function ListView_GetItemPosition(Wnd: HWND; AI: LongInt; var APpt: TPoint): LongInt;
begin
  Result := LongInt(SendMessage(Wnd, LVM_GETITEMPOSITION, WPARAM(AI), LPARAM(@APpt)));
end;

function ListView_GetItemSpacing(Wnd: HWND; AFSmall: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETITEMSPACING, WPARAM(AFSmall), 0);
end;

function ListView_GetItemState(Wnd: HWND; AI: LongInt; AMask: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETITEMSTATE, WPARAM(AI), LPARAM(AMask));
end;

function ListView_GetNextItem(Wnd: HWND; AI: LongInt; AFlags: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETNEXTITEM, WPARAM(AI), MAKELPARAM(AFlags, 0));
end;

function ListView_GetOrigin(Wnd: HWND; var APpt: TPoint): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETORIGIN, 0, LPARAM(@APpt));
end;

function ListView_GetSelectedCount(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETSELECTEDCOUNT, 0, 0);
end;

function ListView_GetStringWidth(Wnd: HWND; APsz: LPCSTR): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETSTRINGWIDTH, 0, LPARAM(APsz));
end;

function ListView_GetTextBkColor(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETTEXTBKCOLOR, 0, 0);
end;

function ListView_GetTextColor(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETTEXTCOLOR, 0, 0);
end;

function ListView_GetTopIndex(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETTOPINDEX, 0, 0);
end;

function ListView_GetViewRect(Wnd: HWND; var APrc: TRect): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_GETVIEWRECT, 0, LPARAM(@APrc));
end;

function ListView_HitTest(Wnd: HWND; var APinfo: LV_HITTESTINFO): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_HITTEST, 0, LPARAM(@APinfo));
end;

function ListView_InsertColumn(Wnd: HWND; AICol: LongInt; var APcol: LV_COLUMN): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_INSERTCOLUMN, WPARAM(AICol), LPARAM(@APcol));
end;

function ListView_InsertItem(Wnd: HWND; var APitem: LV_ITEM): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_INSERTITEM, 0, LPARAM(@APitem));
end;

function ListView_RedrawItems(Wnd: HWND; AIFirst: LongInt; AILast: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_REDRAWITEMS, WPARAM(AIFirst), LPARAM(AILast));
end;

function ListView_Scroll(Wnd: HWND; ADx: LongInt; ADy: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_SCROLL, WPARAM(ADx), LPARAM(ADy));
end;

function ListView_SetBkColor(Wnd: HWND; AClrBk: COLORREF): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_SETBKCOLOR, 0, LPARAM(AClrBk));
end;

function ListView_SetCallbackMask(Wnd: HWND; AMask: UINT): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_SETCALLBACKMASK, WPARAM(AMask), 0);
end;

function ListView_SetColumn(Wnd: HWND; AICol: LongInt; var APcol: LV_COLUMN): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_SETCOLUMN, WPARAM(AICol), LPARAM(@APcol));
end;

function ListView_SetColumnWidth(Wnd: HWND; AICol: LongInt; ACx: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_SETCOLUMNWIDTH, WPARAM(AICol), MAKELPARAM(ACx, 0));
end;

function ListView_SetImageList(Wnd: HWND; AHiml: HIMAGELIST; AIImageList: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_SETIMAGELIST, WPARAM(AIImageList), LPARAM(AHiml));
end;

function ListView_SetItem(Wnd: HWND; var APitem: LV_ITEM): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_SETITEM, 0, LPARAM(@APitem));
end;

function ListView_SetItemCount(Wnd: HWND; ACItems: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_SETITEMCOUNT, WPARAM(ACItems), 0);
end;

function ListView_SetItemPosition(Wnd: HWND; AI: LongInt; AX: LongInt; AY: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_SETITEMPOSITION, WPARAM(AI), MAKELPARAM(AX, AY));
end;

function ListView_SetTextBkColor(Wnd: HWND; AClrTextBk: COLORREF): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_SETTEXTBKCOLOR, 0, LPARAM(AClrTextBk));
end;

function ListView_SetTextColor(Wnd: HWND; AClrText: COLORREF): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_SETTEXTCOLOR, 0, LPARAM(AClrText));
end;

function ListView_SortItems(Wnd: HWND; APfnCompare: PFNLVCOMPARE; ALPrm: LPARAM): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_SORTITEMS, WPARAM(ALPrm), LPARAM(APfnCompare));
end;

function ListView_Update(Wnd: HWND; AI: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, LVM_UPDATE, WPARAM(AI), 0);
end;

function TreeView_InsertItem(Wnd: HWND; ALpis: LPTV_INSERTSTRUCT): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_INSERTITEM, 0, LPARAM(ALpis));
end;

function TreeView_DeleteItem(Wnd: HWND; AHitem: HTREEITEM): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_DELETEITEM, 0, LPARAM(AHitem));
end;

function TreeView_DeleteAllItems(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_DELETEITEM, 0, LPARAM(TVI_ROOT));
end;

function TreeView_Expand(Wnd: HWND; AHitem: HTREEITEM; ACode: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_EXPAND, WPARAM(ACode), LPARAM(AHitem));
end;

function TreeView_GetCount(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_GETCOUNT, 0, 0);
end;

function TreeView_GetIndent(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_GETINDENT, 0, 0);
end;

function TreeView_SetIndent(Wnd: HWND; AIndent: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_SETINDENT, WPARAM(AIndent), 0);
end;

function TreeView_GetImageList(Wnd: HWND; AIImage: WPARAM): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_GETIMAGELIST, WPARAM(AIImage), 0);
end;

function TreeView_SetImageList(Wnd: HWND; AHiml: HIMAGELIST; AIImage: WPARAM): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_SETIMAGELIST, WPARAM(AIImage), LPARAM(AHiml));
end;

function TreeView_GetNextItem(Wnd: HWND; AHitem: HTREEITEM; ACode: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_GETNEXTITEM, WPARAM(ACode), LPARAM(AHitem));
end;

function TreeView_GetChild(Wnd: HWND; AHitem: HTREEITEM): LRESULT;
begin
  Result := TreeView_GetNextItem(Wnd, AHitem, TVGN_CHILD);
end;

function TreeView_GetNextSibling(Wnd: HWND; AHitem: HTREEITEM): LRESULT;
begin
  Result := TreeView_GetNextItem(Wnd, AHitem, TVGN_NEXT);
end;

function TreeView_GetPrevSibling(Wnd: HWND; AHitem: HTREEITEM): LRESULT;
begin
  Result := TreeView_GetNextItem(Wnd, AHitem, TVGN_PREVIOUS);
end;

function TreeView_GetParent(Wnd: HWND; AHitem: HTREEITEM): LRESULT;
begin
  Result := TreeView_GetNextItem(Wnd, AHitem, TVGN_PARENT);
end;

function TreeView_GetFirstVisible(Wnd: HWND): LRESULT;
begin
  Result := TreeView_GetNextItem(Wnd, nil, TVGN_FIRSTVISIBLE);
end;

function TreeView_GetNextVisible(Wnd: HWND; AHitem: HTREEITEM): LRESULT;
begin
  Result := TreeView_GetNextItem(Wnd, AHitem, TVGN_NEXTVISIBLE);
end;

function TreeView_GetPrevVisible(Wnd: HWND; AHitem: HTREEITEM): LRESULT;
begin
  Result := TreeView_GetNextItem(Wnd, AHitem, TVGN_PREVIOUSVISIBLE);
end;

function TreeView_GetSelection(Wnd: HWND): LRESULT;
begin
  Result := TreeView_GetNextItem(Wnd, nil, TVGN_CARET);
end;

function TreeView_GetDropHilight(Wnd: HWND): LRESULT;
begin
  Result := TreeView_GetNextItem(Wnd, nil, TVGN_DROPHILITE);
end;

function TreeView_GetRoot(Wnd: HWND): LRESULT;
begin
  Result := TreeView_GetNextItem(Wnd, nil, TVGN_ROOT);
end;

function TreeView_Select(Wnd: HWND; AHitem: HTREEITEM; ACode: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_SELECTITEM, WPARAM(ACode), LPARAM(AHitem));
end;

function TreeView_SelectItem(Wnd: HWND; AHitem: HTREEITEM): LRESULT;
begin
  Result := TreeView_Select(Wnd, AHitem, TVGN_CARET);
end;

function TreeView_SelectDropTarget(Wnd: HWND; AHitem: HTREEITEM): LRESULT;
begin
  Result := TreeView_Select(Wnd, AHitem, TVGN_DROPHILITE);
end;

function TreeView_SelectSetFirstVisible(Wnd: HWND; AHitem: HTREEITEM): LRESULT;
begin
  Result := TreeView_Select(Wnd, AHitem, TVGN_FIRSTVISIBLE);
end;

function TreeView_GetItem(Wnd: HWND; var APitem: TV_ITEM): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_GETITEM, 0, LPARAM(@APitem));
end;

function TreeView_SetItem(Wnd: HWND; var APitem: TV_ITEM): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_SETITEM, 0, LPARAM(@APitem));
end;

function TreeView_EditLabel(Wnd: HWND; AHitem: HTREEITEM): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_EDITLABEL, 0, LPARAM(AHitem));
end;

function TreeView_GetEditControl(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_GETEDITCONTROL, 0, 0);
end;

function TreeView_GetVisibleCount(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_GETVISIBLECOUNT, 0, 0);
end;

function TreeView_HitTest(Wnd: HWND; ALpht: LPTV_HITTESTINFO): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_HITTEST, 0, LPARAM(ALpht));
end;

function TreeView_CreateDragImage(Wnd: HWND; AHitem: HTREEITEM): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_CREATEDRAGIMAGE, 0, LPARAM(AHitem));
end;

function TreeView_SortChildren(Wnd: HWND; AHitem: HTREEITEM; ARecurse: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_SORTCHILDREN, WPARAM(ARecurse), LPARAM(AHitem));
end;

function TreeView_EnsureVisible(Wnd: HWND; AHitem: HTREEITEM): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_ENSUREVISIBLE, 0, LPARAM(AHitem));
end;

function TreeView_SortChildrenCB(Wnd: HWND; APsort: LPTV_SORTCB; ARecurse: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_SORTCHILDRENCB, WPARAM(ARecurse), LPARAM(APsort));
end;

function TreeView_EndEditLabelNow(Wnd: HWND; AFCancel: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_ENDEDITLABELNOW, WPARAM(AFCancel), 0);
end;

function TreeView_GetISearchString(Wnd: HWND; ALpsz: LPSTR): LRESULT;
begin
  Result := SendMessage(Wnd, TVM_GETISEARCHSTRING, 0, LPARAM(ALpsz));
end;

function TabCtrl_GetImageList(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_GETIMAGELIST, 0, 0);
end;

function TabCtrl_SetImageList(Wnd: HWND; AHiml: HIMAGELIST): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_SETIMAGELIST, 0, LPARAM(AHiml));
end;

function TabCtrl_GetItemCount(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_GETITEMCOUNT, 0, 0);
end;

function TabCtrl_GetItem(Wnd: HWND; AIItem: LongInt; var APitem: TC_ITEM): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_GETITEM, WPARAM(AIItem), LPARAM(@APitem));
end;

function TabCtrl_SetItem(Wnd: HWND; AIItem: LongInt; var APitem: TC_ITEM): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_SETITEM, WPARAM(AIItem), LPARAM(@APitem));
end;

function TabCtrl_InsertItem(Wnd: HWND; AIItem: LongInt; var APitem: TC_ITEM): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_INSERTITEM, WPARAM(AIItem), LPARAM(@APitem));
end;

function TabCtrl_DeleteItem(Wnd: HWND; AI: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_DELETEITEM, WPARAM(AI), 0);
end;

function TabCtrl_DeleteAllItems(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_DELETEALLITEMS, 0, 0);
end;

function TabCtrl_GetItemRect(Wnd: HWND; AI: LongInt; var APrc: TRect): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_GETITEMRECT, WPARAM(AI), LPARAM(@APrc));
end;

function TabCtrl_GetCurSel(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_GETCURSEL, 0, 0);
end;

function TabCtrl_SetCurSel(Wnd: HWND; AI: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_SETCURSEL, WPARAM(AI), 0);
end;

function TabCtrl_HitTest(Wnd: HWND; var APinfo: TC_HITTESTINFO): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_HITTEST, 0, LPARAM(@APinfo));
end;

function TabCtrl_SetItemExtra(Wnd: HWND; ACb: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_SETITEMEXTRA, WPARAM(ACb), 0);
end;

function TabCtrl_AdjustRect(Wnd: HWND; ABLarger: WINBOOL; var APrc: TRect): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_ADJUSTRECT, WPARAM(ABLarger), LPARAM(@APrc));
end;

function TabCtrl_SetItemSize(Wnd: HWND; AX: LongInt; AY: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_SETITEMSIZE, 0, MAKELPARAM(AX, AY));
end;

function TabCtrl_RemoveImage(Wnd: HWND; AI: WPARAM): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_REMOVEIMAGE, WPARAM(AI), 0);
end;

function TabCtrl_SetPadding(Wnd: HWND; ACx: LongInt; ACy: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_SETPADDING, 0, MAKELPARAM(ACx, ACy));
end;

function TabCtrl_GetRowCount(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_GETROWCOUNT, 0, 0);
end;

function TabCtrl_GetToolTips(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_GETTOOLTIPS, 0, 0);
end;

function TabCtrl_SetToolTips(Wnd: HWND; AHwndTT: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_SETTOOLTIPS, WPARAM(AHwndTT), 0);
end;

function TabCtrl_GetCurFocus(Wnd: HWND): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_GETCURFOCUS, 0, 0);
end;

function TabCtrl_SetCurFocus(Wnd: HWND; AI: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, TCM_SETCURFOCUS, WPARAM(AI), 0);
end;

function CommDlg_OpenSave_GetSpecA(Wnd: HWND; APsz: LPSTR; ACbmax: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, CDM_GETSPEC, WPARAM(ACbmax), LPARAM(APsz));
end;

function CommDlg_OpenSave_GetSpecW(Wnd: HWND; APsz: LPWSTR; ACbmax: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, CDM_GETSPEC, WPARAM(ACbmax), LPARAM(APsz));
end;

function CommDlg_OpenSave_GetSpec(Wnd: HWND; APsz: LPSTR; ACbmax: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, CDM_GETSPEC, WPARAM(ACbmax), LPARAM(APsz));
end;

function CommDlg_OpenSave_GetFilePathA(Wnd: HWND; APsz: LPSTR; ACbmax: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, CDM_GETFILEPATH, WPARAM(ACbmax), LPARAM(APsz));
end;

function CommDlg_OpenSave_GetFilePathW(Wnd: HWND; APsz: LPWSTR; ACbmax: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, CDM_GETFILEPATH, WPARAM(ACbmax), LPARAM(APsz));
end;

function CommDlg_OpenSave_GetFilePath(Wnd: HWND; APsz: LPSTR; ACbmax: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, CDM_GETFILEPATH, WPARAM(ACbmax), LPARAM(APsz));
end;

function CommDlg_OpenSave_GetFolderPathA(Wnd: HWND; APsz: LPSTR; ACbmax: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, CDM_GETFOLDERPATH, WPARAM(ACbmax), LPARAM(APsz));
end;

function CommDlg_OpenSave_GetFolderPathW(Wnd: HWND; APsz: LPWSTR; ACbmax: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, CDM_GETFOLDERPATH, WPARAM(ACbmax), LPARAM(APsz));
end;

function CommDlg_OpenSave_GetFolderPath(Wnd: HWND; APsz: LPSTR; ACbmax: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, CDM_GETFOLDERPATH, WPARAM(ACbmax), LPARAM(APsz));
end;

function CommDlg_OpenSave_GetFolderIDList(Wnd: HWND; APidl: Pointer; ACbmax: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, CDM_GETFOLDERIDLIST, WPARAM(ACbmax), LPARAM(APidl));
end;

function CommDlg_OpenSave_SetControlText(Wnd: HWND; AId: LongInt; AText: LPSTR): LRESULT;
begin
  Result := SendMessage(Wnd, CDM_SETCONTROLTEXT, WPARAM(AId), LPARAM(AText));
end;

function CommDlg_OpenSave_HideControl(Wnd: HWND; AId: LongInt): LRESULT;
begin
  Result := SendMessage(Wnd, CDM_HIDECONTROL, WPARAM(AId), 0);
end;

function CommDlg_OpenSave_SetDefExt(Wnd: HWND; APszext: LPSTR): LRESULT;
begin
  Result := SendMessage(Wnd, CDM_SETDEFEXT, 0, LPARAM(APszext));
end;
