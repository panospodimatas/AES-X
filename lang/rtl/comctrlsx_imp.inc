{ ComCtrls's second part: nodes, rows, columns and panels (comctrlsx.inc) on AESXCL's functions }

function ax_node_insert(C: Pointer; AParent, ABefore: Integer; Text: PAnsiChar): Integer; cdecl; external;
procedure ax_node_delete(C: Pointer; N: Integer); cdecl; external;
procedure ax_nodes_clear(C: Pointer); cdecl; external;
function ax_node_move(C: Pointer; N, AParent, ABefore: Integer): Integer; cdecl; external;
function ax_node_text(C: Pointer; N: Integer): PAnsiChar; cdecl; external;
procedure ax_node_set_text(C: Pointer; N: Integer; Text: PAnsiChar); cdecl; external;
function ax_node_parent(C: Pointer; N: Integer): Integer; cdecl; external;
function ax_node_count(C: Pointer; N: Integer): Integer; cdecl; external;
function ax_node_child(C: Pointer; N, I: Integer): Integer; cdecl; external;
function ax_node_near(C: Pointer; N, Which: Integer): Integer; cdecl; external;
function ax_nodes_count(C: Pointer): Integer; cdecl; external;
function ax_node_at(C: Pointer; I: Integer): Integer; cdecl; external;
function ax_node_place(C: Pointer; N: Integer): Integer; cdecl; external;
procedure ax_node_expand(C: Pointer; N, AOn: Integer); cdecl; external;
function ax_node_expanded(C: Pointer; N: Integer): Integer; cdecl; external;
procedure ax_node_set_has_children(C: Pointer; N, AOn: Integer); cdecl; external;
function ax_node_has_children(C: Pointer; N: Integer): Integer; cdecl; external;
procedure ax_node_set_selected_image(C: Pointer; N, Image: Integer); cdecl; external;
procedure ax_node_select(C: Pointer; N: Integer); cdecl; external;
function ax_selected_node(C: Pointer): Integer; cdecl; external;
function ax_event_node(C: Pointer): Integer; cdecl; external;
procedure ax_node_set_data(C: Pointer; N: Integer; Data: Pointer); cdecl; external;
function ax_node_data(C: Pointer; N: Integer): Pointer; cdecl; external;
procedure ax_node_show(C: Pointer; N: Integer); cdecl; external;
function ax_node_at_pos(C: Pointer; X, Y: Integer): Integer; cdecl; external;
function ax_top_node(C: Pointer): Integer; cdecl; external;
procedure ax_set_top_node(C: Pointer; N: Integer); cdecl; external;
function ax_item_image(C: Pointer; I: Integer): Integer; cdecl; external;
procedure ax_set_item_image(C: Pointer; I, Image: Integer); cdecl; external;
procedure ax_set_images(C, List: Pointer); cdecl; external;
procedure ax_set_section_limits(C: Pointer; I, AMin, AMax: Integer); cdecl; external;
function ax_section_has(C: Pointer; I, What: Integer): Integer; cdecl; external;

function ax_items_count(C: Pointer): Integer; cdecl; external;
function ax_item(C: Pointer; I: Integer): PAnsiChar; cdecl; external;
procedure ax_items_insert(C: Pointer; I: Integer; Text: PAnsiChar); cdecl; external;
procedure ax_items_delete(C: Pointer; I: Integer); cdecl; external;
procedure ax_items_clear(C: Pointer); cdecl; external;
procedure ax_set_item(C: Pointer; I: Integer; Text: PAnsiChar); cdecl; external;
procedure ax_set_item_index(C: Pointer; I: Integer); cdecl; external;
function ax_item_index(C: Pointer): Integer; cdecl; external;
procedure ax_set_selected(C: Pointer; I, AOn: Integer); cdecl; external;
function ax_selected(C: Pointer; I: Integer): Integer; cdecl; external;
function ax_sel_count(C: Pointer): Integer; cdecl; external;
procedure ax_set_multi_select(C: Pointer; AOn: Integer); cdecl; external;
function ax_multi_select(C: Pointer): Integer; cdecl; external;
function ax_top_index(C: Pointer): Integer; cdecl; external;
procedure ax_set_item_checked(C: Pointer; I, AOn: Integer); cdecl; external;
function ax_item_checked(C: Pointer; I: Integer): Integer; cdecl; external;
function ax_item_at_pos(C: Pointer; X, Y: Integer): Integer; cdecl; external;
procedure ax_set_item_data(C: Pointer; I: Integer; Data: Pointer); cdecl; external;
function ax_item_data(C: Pointer; I: Integer): Pointer; cdecl; external;
procedure ax_items_order(C, Order: Pointer); cdecl; external;
procedure ax_show_item(C: Pointer; I: Integer); cdecl; external;
procedure ax_set_sub_item(C: Pointer; I, Sub: Integer; Text: PAnsiChar); cdecl; external;
function ax_sub_item(C: Pointer; I, Sub: Integer): PAnsiChar; cdecl; external;
function ax_sub_items_count(C: Pointer; I: Integer): Integer; cdecl; external;
function ax_sections_add(C: Pointer; Text: PAnsiChar; W: Integer): Integer; cdecl; external;
procedure ax_sections_clear(C: Pointer); cdecl; external;
function ax_sections_count(C: Pointer): Integer; cdecl; external;
function ax_section_text(C: Pointer; I: Integer): PAnsiChar; cdecl; external;
procedure ax_set_section_text(C: Pointer; I: Integer; Text: PAnsiChar); cdecl; external;
function ax_section_width(C: Pointer; I: Integer): Integer; cdecl; external;
procedure ax_set_section_width(C: Pointer; I, W: Integer); cdecl; external;
function ax_section_alignment(C: Pointer; I: Integer): Integer; cdecl; external;
procedure ax_set_section_alignment(C: Pointer; I, A: Integer); cdecl; external;
function ax_clicked_section(C: Pointer): Integer; cdecl; external;
procedure ax_set_view_style(C: Pointer; Style: Integer); cdecl; external;
function ax_view_style(C: Pointer): Integer; cdecl; external;
procedure ax_set_check_boxes(C: Pointer; AOn: Integer); cdecl; external;
function ax_check_boxes(C: Pointer): Integer; cdecl; external;
procedure ax_set_row_select(C: Pointer; AOn: Integer); cdecl; external;
function ax_row_select(C: Pointer): Integer; cdecl; external;
procedure ax_set_grid_lines(C: Pointer; AOn: Integer); cdecl; external;
procedure ax_set_owner_data(C: Pointer; AOn: Integer); cdecl; external;
function ax_owner_data(C: Pointer): Integer; cdecl; external;
procedure ax_set_items_count(C: Pointer; N: Integer); cdecl; external;
function npg_find_text: string; external;
function ax_grid_lines(C: Pointer): Integer; cdecl; external;
function ax_ticked_item(C: Pointer): Integer; cdecl; external;

procedure ax_set_items_editable(C: Pointer; AOn: Integer); cdecl; external;
function ax_item_edit(C: Pointer; I: Integer): Integer; cdecl; external;
procedure ax_item_edit_end(C: Pointer; Keep: Integer); cdecl; external;
function ax_item_editing(C: Pointer): Integer; cdecl; external;
function ax_item_place(C: Pointer; I, Sub, Part: Integer; X1, Y1, X2, Y2: Pointer): Integer; cdecl; external;
procedure npg_view_draws(Bind: Pointer; What: Integer); cdecl; external;
function npg_canvas_begin(Bind, Col, Row, Rect: Pointer): Integer; cdecl; external;
procedure npg_canvas_end(Bind: Pointer); cdecl; external;

function ax_panels_add(C: Pointer; W: Integer): Integer; cdecl; external;
procedure ax_panels_clear(C: Pointer); cdecl; external;
function ax_panels_count(C: Pointer): Integer; cdecl; external;
function ax_panel_text(C: Pointer; I: Integer): PAnsiChar; cdecl; external;
procedure ax_set_panel_text(C: Pointer; I: Integer; Text: PAnsiChar); cdecl; external;
function ax_panel_width(C: Pointer; I: Integer): Integer; cdecl; external;
procedure ax_set_panel_width(C: Pointer; I, W: Integer); cdecl; external;
function ax_panel_alignment(C: Pointer; I: Integer): Integer; cdecl; external;
procedure ax_set_panel_alignment(C: Pointer; I, A: Integer); cdecl; external;
function ax_panel_bevel(C: Pointer; I: Integer): Integer; cdecl; external;
procedure ax_set_panel_bevel(C: Pointer; I, AOn: Integer); cdecl; external;
function ax_panel_owner_draw(C: Pointer; I: Integer): Integer; cdecl; external;
procedure ax_set_panel_owner_draw(C: Pointer; I, AOn: Integer); cdecl; external;
function ax_simple_panel(C: Pointer): Integer; cdecl; external;
procedure ax_set_simple_panel(C: Pointer; AOn: Integer); cdecl; external;
function ax_size_grip(C: Pointer): Integer; cdecl; external;
procedure ax_set_size_grip(C: Pointer; AOn: Integer); cdecl; external;

const
  { gxpgui.h's NPG_E_ }
  leSelect = 105;
  leChecked = 106;
  leColumn = 107;
  leColumnSized = 108;
  leExpanded = 109;
  leCollapsed = 110;
  leNodeQuery = 111;
  leItemsQuery = 143;
  leDrawItem = 124;
  leItemDraw = 145;
  leItemEdit = 146;
  { aesxcl.h's AX_IE*, AX_ID*, AX_ODAFTER }
  ieBegin = 0;
  ieEnd = 1;
  idView = 1;
  idItems = 2;
  idCells = 4;
  idAfter = 8;
  odAfter = $10000;
  iqData = 0;
  iqHint = 1;
  iqFind = 2;
  { aesxcl.h's AX_NN* and AX_NQ* }
  nnFirst = 0;
  nnLast = 1;
  nnNext = 2;
  nnPrev = 3;
  nnAfter = 4;
  nnBefore = 5;
  nqChange = 0;
  nqExpand = 1;

type
  TSortCompare = function(A, B: Pointer): Integer of object;

{ ---- an item drawn by the program, edited (gxpgui.h's NPG_E_ITEMDRAW, NPG_E_ITEMEDIT) ---- }

type
  TDrawQuery = record
    Item, Sub, State, Rest, Ink, Ground, Style: Integer;
  end;
  PDrawQuery = ^TDrawQuery;
  TEditQuery = record
    Item, What, Answer: Integer;
  end;
  PEditQuery = ^TEditQuery;
  { the canvas as the program gets it: what it changed of it is the item's look }
  TLookWas = record
    Ink, Ground: Integer;
    Style: TFontStyles;
  end;

function LookBegin(C: TControl; Canvas: TCanvas; Q: PDrawQuery; var R: TRect; var Was: TLookWas): Boolean;
var
  I, B: Integer;
  Box: array[0..3] of Integer;
begin
  Result := npg_canvas_begin(C.NCBind, @I, @B, @Box[0]) <> 0;
  if not Result then
    Exit;
  R := Rect(Box[0], Box[1], Box[2], Box[3]);
  Canvas.NPSetClip(R, True);
  Canvas.Font := C.Font;
  Canvas.Brush.Style := bsSolid;
  if Q^.State and 1 <> 0 then
  begin
    Canvas.Brush.Color := clHighlight;
    Canvas.Font.Color := clHighlightText;
  end
  else
    Canvas.Brush.Color := C.Color;
  if Q^.State and 4 <> 0 then
    Canvas.Font.Color := clGrayText;
  Was.Ink := ColorToRGB(Canvas.Font.Color);
  Was.Ground := ColorToRGB(Canvas.Brush.Color);
  Was.Style := Canvas.Font.Style;
end;

procedure LookEnd(C: TControl; Canvas: TCanvas; Q: PDrawQuery; const Was: TLookWas; Rest: Boolean);
begin
  Q^.Rest := Ord(Rest);
  if ColorToRGB(Canvas.Font.Color) <> Was.Ink then
    Q^.Ink := ColorToRGB(Canvas.Font.Color);
  if ColorToRGB(Canvas.Brush.Color) <> Was.Ground then
    Q^.Ground := ColorToRGB(Canvas.Brush.Color);
  if Canvas.Font.Style <> Was.Style then
  begin
    Q^.Style := 0;
    if fsBold in Canvas.Font.Style then
      Q^.Style := Q^.Style or 1;
    if fsItalic in Canvas.Font.Style then
      Q^.Style := Q^.Style or 2;
    if fsUnderline in Canvas.Font.Style then
      Q^.Style := Q^.Style or 4;
    if fsStrikeOut in Canvas.Font.Style then
      Q^.Style := Q^.Style or 8;
  end;
  Canvas.NPSetClip(Rect(0, 0, 0, 0), False);
  npg_canvas_end(C.NCBind);
end;

function LookState(State: Integer): TCustomDrawState;
begin
  Result := [];
  if State and 1 <> 0 then
    Include(Result, cdsSelected);
  if State and 4 <> 0 then
    Include(Result, cdsDisabled);
  if State and 8 <> 0 then
    Include(Result, cdsChecked);
  if State and 16 <> 0 then
    Include(Result, cdsFocused);
end;

function LookStage(State: Integer): TCustomDrawStage;
begin
  if State and odAfter <> 0 then
    Result := cdPostPaint
  else
    Result := cdPrePaint;
end;

function PlaceOf(C: Pointer; I, Part: Integer): TRect;
begin
  ax_item_place(C, I, 0, Part, @Result.Left, @Result.Top, @Result.Right, @Result.Bottom);
end;

function ImagesOf(L: TImageList): Pointer;
begin
  Result := nil;
  if (L <> nil) and (L.NCBind <> nil) then
    Result := npg_bind_control(L.NCBind);
end;

{ equal ones stay as they were }
procedure SortObjects(L: TList; Cmp: TSortCompare);
var
  T: TList;
  N, W, Lo, Mid, Hi, I, J, K: Integer;
begin
  N := L.Count;
  T := TList.Create;
  try
    T.Count := N;
    W := 1;
    while W < N do
    begin
      Lo := 0;
      while Lo < N do
      begin
        Mid := Lo + W;
        if Mid > N then Mid := N;
        Hi := Lo + 2 * W;
        if Hi > N then Hi := N;
        I := Lo;
        J := Mid;
        for K := Lo to Hi - 1 do
          if (I < Mid) and ((J >= Hi) or (Cmp(L[I], L[J]) <= 0)) then
          begin
            T[K] := L[I];
            Inc(I);
          end
          else
          begin
            T[K] := L[J];
            Inc(J);
          end;
        Lo := Hi;
      end;
      for K := 0 to N - 1 do
        L[K] := T[K];
      W := 2 * W;
    end;
  finally
    T.Free;
  end;
end;

{ ---- a tree view ---- }

type
  { what a sort asks: the program's function, the tree's OnCompare, or the texts }
  TNodeOrder = class
    Tree: TTreeView;
    Proc: TTVCompare;
    Data: PtrInt;
    function Compare(A, B: Pointer): Integer;
  end;

function TNodeOrder.Compare(A, B: Pointer): Integer;
begin
  Result := 0;
  if Assigned(Proc) then
    Result := Proc(TTreeNode(A), TTreeNode(B), Data)
  else if Assigned(Tree.FOnCompare) then
    Tree.FOnCompare(Tree, TTreeNode(A), TTreeNode(B), Integer(Data), Result)
  else
    Result := AnsiCompareText(TTreeNode(A).Text, TTreeNode(B).Text);
end;

constructor TTreeNode.Create(AOwner: TTreeNodes);
begin
  inherited Create;
  FNodes := AOwner;
  FID := -1;
  FAt := -1;
  FStateIndex := -1;
  FSelectedIndex := -1;
end;

destructor TTreeNode.Destroy;
begin
  if (FNodes <> nil) and (FID >= 0) and not FDead then
    FNodes.Drop(Self);
  inherited Destroy;
end;

procedure TTreeNode.Assign(Source: TPersistent);
var
  N: TTreeNode;
begin
  if Source is TTreeNode then
  begin
    N := TTreeNode(Source);
    Text := N.Text;
    Data := N.Data;
    ImageIndex := N.ImageIndex;
    SelectedIndex := N.SelectedIndex;
    StateIndex := N.StateIndex;
  end
  else
    inherited Assign(Source);
end;

function TTreeNode.Ctl: Pointer;
begin
  Result := FNodes.Ctl;
end;

function TTreeNode.Near(Which: Integer): TTreeNode;
begin
  Result := FNodes.Obj(ax_node_near(Ctl, FID, Which));
end;

function TTreeNode.GetText: string;
begin
  Result := npg_cstr(ax_node_text(Ctl, FID));
end;

procedure TTreeNode.SetText(const Value: string);
begin
  ax_node_set_text(Ctl, FID, PAnsiChar(Value));
  if (FNodes.FUpdates = 0) and (FNodes.FTree.FSortType in [stText, stBoth]) then
    FNodes.Sort(ax_node_parent(Ctl, FID), nil, 0, False);
end;

function TTreeNode.DisplayRect(TextOnly: Boolean): TRect;
begin
  Result := PlaceOf(Ctl, FID, Ord(TextOnly) * 2);
end;

function TTreeNode.EditText: Boolean;
begin
  Result := ax_item_edit(Ctl, FID) <> 0;
end;

procedure TTreeNode.EndEdit(Cancel: Boolean);
begin
  if ax_item_editing(Ctl) = FID then
    ax_item_edit_end(Ctl, Ord(not Cancel));
end;

function TTreeNode.GetParent: TTreeNode;
begin
  Result := FNodes.Obj(ax_node_parent(Ctl, FID));
end;

function TTreeNode.GetLevel: Integer;
var
  P: Integer;
begin
  Result := 0;
  P := ax_node_parent(Ctl, FID);
  while P >= 0 do
  begin
    Inc(Result);
    P := ax_node_parent(Ctl, P);
  end;
end;

function TTreeNode.GetCount: Integer;
begin
  Result := ax_node_count(Ctl, FID);
end;

function TTreeNode.GetItem(Index: Integer): TTreeNode;
begin
  Result := FNodes.Obj(ax_node_child(Ctl, FID, Index));
  if Result = nil then
    raise EListError.CreateFmt('List index out of bounds (%d)', [Index]);
end;

function TTreeNode.GetIndex: Integer;
var
  N: Integer;
begin
  Result := -1;
  N := FID;
  while N >= 0 do
  begin
    Inc(Result);
    N := ax_node_near(Ctl, N, nnPrev);
  end;
end;

function TTreeNode.GetAbsoluteIndex: Integer;
begin
  Result := ax_node_place(Ctl, FID);
end;

function TTreeNode.GetHasChildren: Boolean;
begin
  Result := ax_node_has_children(Ctl, FID) <> 0;
end;

procedure TTreeNode.SetHasChildren(Value: Boolean);
begin
  ax_node_set_has_children(Ctl, FID, Ord(Value));
end;

function TTreeNode.GetExpanded: Boolean;
begin
  Result := ax_node_expanded(Ctl, FID) <> 0;
end;

procedure TTreeNode.SetExpanded(Value: Boolean);
begin
  ax_node_expand(Ctl, FID, Ord(Value));
end;

function TTreeNode.GetSelected: Boolean;
begin
  Result := ax_selected_node(Ctl) = FID;
end;

procedure TTreeNode.SetSelected(Value: Boolean);
begin
  if Value then
    ax_node_select(Ctl, FID)
  else if Selected then
    ax_node_select(Ctl, -1);
end;

function TTreeNode.GetImageIndex: Integer;
begin
  Result := ax_item_image(Ctl, FID);
end;

procedure TTreeNode.SetImageIndex(Value: Integer);
begin
  ax_set_item_image(Ctl, FID, Value);
end;

procedure TTreeNode.SetSelectedIndex(Value: Integer);
begin
  FSelectedIndex := Value;
  ax_node_set_selected_image(Ctl, FID, Value);
end;

function TTreeNode.GetTreeView: TTreeView;
begin
  Result := FNodes.FTree;
end;

function TTreeNode.GetVisible: Boolean;
var
  P: Integer;
begin
  P := ax_node_parent(Ctl, FID);
  while (P >= 0) and (ax_node_expanded(Ctl, P) <> 0) do
    P := ax_node_parent(Ctl, P);
  Result := P < 0;
end;

procedure TTreeNode.Delete;
begin
  if not FDead then
    Free;
end;

procedure TTreeNode.DeleteChildren;
begin
  while ax_node_near(Ctl, FID, nnLast) >= 0 do
    Near(nnLast).Free;
  ax_node_set_has_children(Ctl, FID, 0);
end;

procedure TTreeNode.Expand(Recurse: Boolean);
var
  N, Up: Integer;
begin
  Expanded := True;
  if Recurse then
  begin
    N := ax_node_near(Ctl, FID, nnFirst);
    while N >= 0 do
    begin
      Up := ax_node_near(Ctl, N, nnNext);
      FNodes.Obj(N).Expand(True);
      N := Up;
    end;
  end;
end;

procedure TTreeNode.Collapse(Recurse: Boolean);
var
  N, Up: Integer;
begin
  if Recurse then
  begin
    N := ax_node_near(Ctl, FID, nnFirst);
    while N >= 0 do
    begin
      Up := ax_node_near(Ctl, N, nnNext);
      FNodes.Obj(N).Collapse(True);
      N := Up;
    end;
  end;
  Expanded := False;
end;

function TTreeNode.GetFirstChild: TTreeNode;
begin
  Result := Near(nnFirst);
end;

function TTreeNode.GetLastChild: TTreeNode;
begin
  Result := Near(nnLast);
end;

function TTreeNode.GetNextSibling: TTreeNode;
begin
  Result := Near(nnNext);
end;

function TTreeNode.GetPrevSibling: TTreeNode;
begin
  Result := Near(nnPrev);
end;

function TTreeNode.GetNextChild(Value: TTreeNode): TTreeNode;
begin
  Result := nil;
  if Value <> nil then
    Result := Value.GetNextSibling;
end;

function TTreeNode.GetPrevChild(Value: TTreeNode): TTreeNode;
begin
  Result := nil;
  if Value <> nil then
    Result := Value.GetPrevSibling;
end;

function TTreeNode.GetNext: TTreeNode;
begin
  Result := Near(nnAfter);
end;

function TTreeNode.GetPrev: TTreeNode;
begin
  Result := Near(nnBefore);
end;

function TTreeNode.GetNextVisible: TTreeNode;
begin
  Result := GetNext;
  while (Result <> nil) and not Result.IsVisible do
    Result := Result.GetNext;
end;

function TTreeNode.GetPrevVisible: TTreeNode;
begin
  Result := GetPrev;
  while (Result <> nil) and not Result.IsVisible do
    Result := Result.GetPrev;
end;

function TTreeNode.HasAsParent(Value: TTreeNode): Boolean;
var
  P: Integer;
begin
  Result := False;
  if Value = nil then
    Exit;
  P := ax_node_parent(Ctl, FID);
  while (P >= 0) and (P <> Value.FID) do
    P := ax_node_parent(Ctl, P);
  Result := P >= 0;
end;

function TTreeNode.IndexOf(Value: TTreeNode): Integer;
begin
  Result := -1;
  if (Value <> nil) and (Value.FNodes = FNodes) and (ax_node_parent(Ctl, Value.FID) = FID) then
    Result := Value.Index;
end;

procedure TTreeNode.MakeVisible;
begin
  ax_node_show(Ctl, FID);
end;

procedure TTreeNode.MoveTo(Destination: TTreeNode; Mode: TNodeAttachMode);
var
  P, B: Integer;
begin
  P := -1;
  B := -1;
  if Destination <> nil then
    if Mode in [naAddChild, naAddChildFirst] then
      P := Destination.FID
    else
      P := ax_node_parent(Ctl, Destination.FID);
  case Mode of
    naAddFirst, naAddChildFirst: B := ax_node_near(Ctl, P, nnFirst);
    naInsert:
      if Destination <> nil then
        B := Destination.FID;
  end;
  ax_node_move(Ctl, FID, P, B);
end;

function TTreeNode.AlphaSort(ARecurse: Boolean): Boolean;
begin
  Result := CustomSort(nil, 0, ARecurse);
end;

function TTreeNode.CustomSort(SortProc: TTVCompare; Data: PtrInt; ARecurse: Boolean): Boolean;
begin
  Result := True;
  FNodes.Sort(FID, SortProc, Data, ARecurse);
end;

{ TTreeNodesEnumerator }

constructor TTreeNodesEnumerator.Create(ANodes: TTreeNodes);
begin
  inherited Create;
  FNodes := ANodes;
  FAt := -2;
end;

function TTreeNodesEnumerator.GetCurrent: TTreeNode;
begin
  Result := FNodes.Obj(FAt);
end;

function TTreeNodesEnumerator.MoveNext: Boolean;
begin
  if FAt = -2 then
    FAt := ax_node_near(FNodes.Ctl, -1, nnFirst)
  else if FAt >= 0 then
    FAt := ax_node_near(FNodes.Ctl, FAt, nnAfter);
  Result := FAt >= 0;
end;

{ TTreeNodes }

constructor TTreeNodes.Create(AOwner: TTreeView);
begin
  inherited Create;
  FTree := AOwner;
  FObjs := TList.Create;
end;

{ the tree goes: each node's object with it, told as deleted }
destructor TTreeNodes.Destroy;
var
  N: TTreeNode;
begin
  while FObjs.Count > 0 do
  begin
    N := TTreeNode(FObjs[FObjs.Count - 1]);
    ax_node_set_data(Ctl, N.FID, nil);
    Forget(N);
    N.Free;
  end;
  FObjs.Free;
  inherited Destroy;
end;

function TTreeNodes.Ctl: Pointer;
begin
  Result := FTree.Handle;
end;

function TTreeNodes.Obj(ID: Integer): TTreeNode;
var
  C: Pointer;
begin
  Result := nil;
  if ID < 0 then
    Exit;
  C := Ctl;
  Result := TTreeNode(ax_node_data(C, ID));
  if Result = nil then
  begin
    Result := TTreeNode.Create(Self);
    Result.FID := ID;
    Result.FAt := FObjs.Add(Result);
    ax_node_set_data(C, ID, Result);
  end;
end;

function TTreeNodes.Put(AParent, ABefore: Integer; const S: string; Ptr: Pointer): TTreeNode;
begin
  Result := Obj(ax_node_insert(Ctl, AParent, ABefore, PAnsiChar(S)));
  if Result = nil then
    Exit;
  Result.FData := Ptr;
  if (FUpdates = 0) and (FTree.FSortType <> stNone) then
    Sort(AParent, nil, 0, False);
  if Assigned(FTree.FOnAddition) then
    FTree.FOnAddition(FTree, Result);
end;

{ an object off the list, its node about to go }
procedure TTreeNodes.Forget(N: TTreeNode);
var
  L: TTreeNode;
begin
  N.FDead := True;
  if Assigned(FTree.FOnDeletion) then
    FTree.FOnDeletion(FTree, N);
  L := TTreeNode(FObjs[FObjs.Count - 1]);
  FObjs[N.FAt] := L;
  L.FAt := N.FAt;
  FObjs.Delete(FObjs.Count - 1);
end;

procedure TTreeNodes.ForgetUnder(ID: Integer);
var
  K: Integer;
  N: TTreeNode;
begin
  K := ax_node_near(Ctl, ID, nnFirst);
  while K >= 0 do
  begin
    ForgetUnder(K);
    if Assigned(FTree.FOnDeletion) then
      N := Obj(K)
    else
      N := TTreeNode(ax_node_data(Ctl, K));
    if N <> nil then
    begin
      Forget(N);
      ax_node_set_data(Ctl, K, nil);
      N.Free;
    end;
    K := ax_node_near(Ctl, K, nnNext);
  end;
end;

{ a node freed: its children and its line with it }
procedure TTreeNodes.Drop(N: TTreeNode);
begin
  ForgetUnder(N.FID);
  Forget(N);
  ax_node_set_data(Ctl, N.FID, nil);
  ax_node_delete(Ctl, N.FID);
end;

procedure TTreeNodes.Assign(Source: TPersistent);

  procedure Copy(From: TTreeNode; Under: TTreeNode);
  var
    N: TTreeNode;
  begin
    while From <> nil do
    begin
      N := AddChild(Under, From.Text);
      N.Assign(From);
      Copy(From.GetFirstChild, N);
      From := From.GetNextSibling;
    end;
  end;

begin
  if Source is TTreeNodes then
  begin
    if Source = Self then
      Exit;
    BeginUpdate;
    try
      Clear;
      Copy(TTreeNodes(Source).GetFirstNode, nil);
    finally
      EndUpdate;
    end;
  end
  else
    inherited Assign(Source);
end;

function TTreeNodes.GetCount: Integer;
begin
  Result := ax_nodes_count(Ctl);
end;

function TTreeNodes.GetItem(Index: Integer): TTreeNode;
begin
  Result := Obj(ax_node_at(Ctl, Index));
  if Result = nil then
    raise EListError.CreateFmt('List index out of bounds (%d)', [Index]);
end;

procedure TTreeNodes.SetItem(Index: Integer; Value: TTreeNode);
begin
  GetItem(Index).Assign(Value);
end;

function ParentOf(C: Pointer; Sibling: TTreeNode): Integer;
begin
  Result := -1;
  if Sibling <> nil then
    Result := ax_node_parent(C, Sibling.FID);
end;

function IdOf(N: TTreeNode): Integer;
begin
  Result := -1;
  if N <> nil then
    Result := N.FID;
end;

function TTreeNodes.Add(Sibling: TTreeNode; const S: string): TTreeNode;
begin
  Result := Put(ParentOf(Ctl, Sibling), -1, S, nil);
end;

function TTreeNodes.AddObject(Sibling: TTreeNode; const S: string; Ptr: Pointer): TTreeNode;
begin
  Result := Put(ParentOf(Ctl, Sibling), -1, S, Ptr);
end;

function TTreeNodes.AddFirst(Sibling: TTreeNode; const S: string): TTreeNode;
begin
  Result := AddObjectFirst(Sibling, S, nil);
end;

function TTreeNodes.AddObjectFirst(Sibling: TTreeNode; const S: string; Ptr: Pointer): TTreeNode;
var
  P: Integer;
begin
  P := ParentOf(Ctl, Sibling);
  Result := Put(P, ax_node_near(Ctl, P, nnFirst), S, Ptr);
end;

function TTreeNodes.AddChild(AParent: TTreeNode; const S: string): TTreeNode;
begin
  Result := Put(IdOf(AParent), -1, S, nil);
end;

function TTreeNodes.AddChildObject(AParent: TTreeNode; const S: string; Ptr: Pointer): TTreeNode;
begin
  Result := Put(IdOf(AParent), -1, S, Ptr);
end;

function TTreeNodes.AddChildFirst(AParent: TTreeNode; const S: string): TTreeNode;
begin
  Result := AddChildObjectFirst(AParent, S, nil);
end;

function TTreeNodes.AddChildObjectFirst(AParent: TTreeNode; const S: string; Ptr: Pointer): TTreeNode;
begin
  Result := Put(IdOf(AParent), ax_node_near(Ctl, IdOf(AParent), nnFirst), S, Ptr);
end;

function TTreeNodes.Insert(Sibling: TTreeNode; const S: string): TTreeNode;
begin
  Result := Put(ParentOf(Ctl, Sibling), IdOf(Sibling), S, nil);
end;

function TTreeNodes.InsertObject(Sibling: TTreeNode; const S: string; Ptr: Pointer): TTreeNode;
begin
  Result := Put(ParentOf(Ctl, Sibling), IdOf(Sibling), S, Ptr);
end;

procedure TTreeNodes.Delete(Node: TTreeNode);
begin
  if Node <> nil then
    Node.Delete;
end;

procedure TTreeNodes.Clear;
begin
  if Count = 0 then
    Exit;
  ForgetUnder(-1);
  ax_nodes_clear(Ctl);
end;

procedure TTreeNodes.BeginUpdate;
begin
  Inc(FUpdates);
end;

procedure TTreeNodes.EndUpdate;
begin
  if FUpdates > 0 then
    Dec(FUpdates);
  if (FUpdates = 0) and (FTree.FSortType <> stNone) then
    Sort(-1, nil, 0, True);
end;

function TTreeNodes.GetFirstNode: TTreeNode;
begin
  Result := Obj(ax_node_near(Ctl, -1, nnFirst));
end;

function TTreeNodes.GetNode(ItemId: Integer): TTreeNode;
begin
  Result := nil;
  if ax_node_place(Ctl, ItemId) >= 0 then
    Result := Obj(ItemId);
end;

function TTreeNodes.GetEnumerator: TTreeNodesEnumerator;
begin
  Result := TTreeNodesEnumerator.Create(Self);
end;

procedure TTreeNodes.Sort(AParent: Integer; Proc: TTVCompare; Data: PtrInt; Recurse: Boolean);
var
  L: TList;
  O: TNodeOrder;
  I: Integer;
begin
  L := TList.Create;
  O := TNodeOrder.Create;
  try
    I := ax_node_near(Ctl, AParent, nnFirst);
    while I >= 0 do
    begin
      L.Add(Obj(I));
      I := ax_node_near(Ctl, I, nnNext);
    end;
    O.Tree := FTree;
    O.Proc := Proc;
    O.Data := Data;
    SortObjects(L, O.Compare);
    if L.Count > 1 then
      for I := 0 to L.Count - 1 do
        ax_node_move(Ctl, TTreeNode(L[I]).FID, AParent, -1);
    if Recurse then
      for I := 0 to L.Count - 1 do
        Sort(TTreeNode(L[I]).FID, Proc, Data, True);
  finally
    O.Free;
    L.Free;
  end;
end;

function TTreeNodes.AlphaSort(ARecurse: Boolean): Boolean;
begin
  Result := CustomSort(nil, 0, ARecurse);
end;

function TTreeNodes.CustomSort(SortProc: TTVCompare; Data: PtrInt; ARecurse: Boolean): Boolean;
begin
  Result := True;
  Sort(-1, SortProc, Data, ARecurse);
end;

{ TTreeView }

constructor TTreeView.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FNodes := TTreeNodes.Create(Self);
  FHideSelection := True;
  FShowButtons := True;
  FShowLines := True;
  FShowRoot := True;
end;

destructor TTreeView.Destroy;
begin
  FNodes.Free;
  FNodes := nil;
  inherited Destroy;
end;

procedure TTreeView.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  ax_set_items_editable(Handle, Ord(not FReadOnly));
  TellDraws;
end;

procedure TTreeView.SetReadOnly(Value: Boolean);
begin
  FReadOnly := Value;
  ax_set_items_editable(Handle, Ord(not FReadOnly));
end;

function TTreeView.IsEditing: Boolean;
begin
  Result := ax_item_editing(Handle) >= 0;
end;

procedure TTreeView.SetOnCustomDraw(const Value: TTVCustomDrawEvent);
begin
  FOnCustomDraw := Value;
  TellDraws;
end;

procedure TTreeView.SetOnCustomDrawItem(const Value: TTVCustomDrawItemEvent);
begin
  FOnCustomDrawItem := Value;
  TellDraws;
end;

procedure TTreeView.SetOnAdvancedCustomDraw(const Value: TTVAdvancedCustomDrawEvent);
begin
  FOnAdvancedCustomDraw := Value;
  TellDraws;
end;

procedure TTreeView.SetOnAdvancedCustomDrawItem(const Value: TTVAdvancedCustomDrawItemEvent);
begin
  FOnAdvancedCustomDrawItem := Value;
  TellDraws;
end;

procedure TTreeView.TellDraws;
var
  W: Integer;
begin
  if NCBind = nil then
    Exit;
  W := 0;
  if Assigned(FOnCustomDraw) or Assigned(FOnAdvancedCustomDraw) then
    W := W or idView;
  if Assigned(FOnCustomDrawItem) or Assigned(FOnAdvancedCustomDrawItem) then
    W := W or idItems;
  if Assigned(FOnAdvancedCustomDraw) or Assigned(FOnAdvancedCustomDrawItem) then
    W := W or idAfter;
  npg_view_draws(NCBind, W);
end;

procedure TTreeView.DrawAsked(Query: Pointer);
var
  Q: PDrawQuery;
  R: TRect;
  Was: TLookWas;
  N: TTreeNode;
  S: TCustomDrawState;
  Rest, Pictures: Boolean;
begin
  Q := Query;
  if not LookBegin(Self, Canvas, Q, R, Was) then
    Exit;
  Rest := True;
  Pictures := True;
  try
    if Q^.Item < 0 then
    begin
      if Assigned(FOnCustomDraw) and (Q^.State and odAfter = 0) then
        FOnCustomDraw(Self, R, Rest);
      if Assigned(FOnAdvancedCustomDraw) and Rest then
        FOnAdvancedCustomDraw(Self, R, LookStage(Q^.State), Rest);
    end
    else
    begin
      N := FNodes.Obj(Q^.Item);
      S := LookState(Q^.State);
      if Assigned(FOnCustomDrawItem) and (Q^.State and odAfter = 0) then
        FOnCustomDrawItem(Self, N, S, Rest);
      if Assigned(FOnAdvancedCustomDrawItem) and Rest then
        FOnAdvancedCustomDrawItem(Self, N, S, LookStage(Q^.State), Pictures, Rest);
    end;
  finally
    LookEnd(Self, Canvas, Q, Was, Rest);
  end;
end;

procedure TTreeView.EditAsked(Query: Pointer);
var
  Q: PEditQuery;
  N: TTreeNode;
  May: Boolean;
  S: string;
begin
  Q := Query;
  N := FNodes.Obj(Q^.Item);
  if Q^.What = ieBegin then
  begin
    May := True;
    if Assigned(FOnEditing) then
      FOnEditing(Self, N, May);
    Q^.Answer := Ord(May);
  end
  else if Q^.What = ieEnd then
  begin
    S := npg_find_text;
    Q^.Answer := 0;
    if Assigned(FOnEdited) then
      FOnEdited(Self, N, S);
    if (N <> nil) and (ax_node_place(Handle, Q^.Item) >= 0) then
      N.Text := S;
  end
  else if Assigned(FOnCancelEdit) then
    FOnCancelEdit(Self, N);
end;

function TTreeView.NPEvent(Event: Integer; Key: Pointer = nil): Integer;
var
  Q: ^Integer;
  N: TTreeNode;
  May: Boolean;
begin
  Result := 1;
  if FNodes = nil then
    Exit;
  if (Event = leNodeQuery) and (Key <> nil) then
  begin
    { gxpgui.c's: the node, what is asked, the answer }
    Q := Key;
    N := FNodes.Obj(Q^);
    Inc(Q);
    May := True;
    if Q^ = nqChange then
    begin
      if Assigned(FOnChanging) then
        FOnChanging(Self, N, May);
    end
    else if Q^ = nqExpand then
    begin
      if Assigned(FOnExpanding) then
        FOnExpanding(Self, N, May);
    end
    else if Assigned(FOnCollapsing) then
      FOnCollapsing(Self, N, May);
    Inc(Q);
    Q^ := Ord(May);
  end
  else if (Event = leItemDraw) and (Key <> nil) then
    DrawAsked(Key)
  else if (Event = leItemEdit) and (Key <> nil) then
    EditAsked(Key)
  else if Event = leExpanded then
  begin
    if Assigned(FOnExpanded) then
      FOnExpanded(Self, FNodes.Obj(ax_event_node(Handle)));
  end
  else if Event = leCollapsed then
  begin
    if Assigned(FOnCollapsed) then
      FOnCollapsed(Self, FNodes.Obj(ax_event_node(Handle)));
  end
  else
    Result := inherited NPEvent(Event, Key);
end;

procedure TTreeView.Change;
begin
  if Assigned(FOnTVChange) then
    FOnTVChange(Self, Selected);
end;

function TTreeView.GetItems: TTreeNodes;
begin
  Result := FNodes;
end;

procedure TTreeView.SetItems(Value: TTreeNodes);
begin
  FNodes.Assign(Value);
end;

function TTreeView.GetSelection: TTreeNode;
begin
  Result := FNodes.Obj(ax_selected_node(Handle));
end;

procedure TTreeView.SetSelection(Value: TTreeNode);
begin
  ax_node_select(Handle, IdOf(Value));
end;

function TTreeView.GetTopItem: TTreeNode;
begin
  Result := FNodes.Obj(ax_top_node(Handle));
end;

procedure TTreeView.SetTopItem(Value: TTreeNode);
begin
  if Value <> nil then
    ax_set_top_node(Handle, Value.FID);
end;

procedure TTreeView.SetImages(Value: TImageList);
begin
  FImages := Value;
  ax_set_images(Handle, ImagesOf(Value));
end;

procedure TTreeView.SetSortType(Value: TSortType);
begin
  FSortType := Value;
  if Value <> stNone then
    AlphaSort;
end;

procedure TTreeView.FullExpand;
var
  N: TTreeNode;
begin
  N := FNodes.GetFirstNode;
  while N <> nil do
  begin
    N.Expand(True);
    N := N.GetNextSibling;
  end;
end;

procedure TTreeView.FullCollapse;
var
  N: TTreeNode;
begin
  N := FNodes.GetFirstNode;
  while N <> nil do
  begin
    N.Collapse(True);
    N := N.GetNextSibling;
  end;
end;

function TTreeView.GetNodeAt(X, Y: Integer): TTreeNode;
begin
  Result := FNodes.Obj(ax_node_at_pos(Handle, X, Y));
end;

function TTreeView.AlphaSort(ARecurse: Boolean): Boolean;
begin
  Result := FNodes.CustomSort(nil, 0, ARecurse);
end;

function TTreeView.CustomSort(SortProc: TTVCompare; Data: PtrInt; ARecurse: Boolean): Boolean;
begin
  Result := FNodes.CustomSort(SortProc, Data, ARecurse);
end;

procedure TTreeView.LoadFromFile(const FileName: string);
var
  F: TFileStream;
begin
  F := TFileStream.Create(FileName, fmOpenRead or fmShareDenyWrite);
  try
    LoadFromStream(F);
  finally
    F.Free;
  end;
end;

procedure TTreeView.SaveToFile(const FileName: string);
var
  F: TFileStream;
begin
  F := TFileStream.Create(FileName, fmCreate);
  try
    SaveToStream(F);
  finally
    F.Free;
  end;
end;

procedure TTreeView.LoadFromStream(Stream: TStream);
var
  L: TStringList;
  I, Level: Integer;
  S: string;
  N: TTreeNode;
begin
  L := TStringList.Create;
  FNodes.BeginUpdate;
  try
    L.LoadFromStream(Stream);
    FNodes.Clear;
    N := nil;
    for I := 0 to L.Count - 1 do
    begin
      S := L[I];
      Level := 0;
      while (Level < Length(S)) and ((S[Level + 1] = #9) or (S[Level + 1] = ' ')) do
        Inc(Level);
      if Level = Length(S) then
        Continue;
      if (N = nil) and (Level > 0) or (N <> nil) and (Level > N.Level + 1) then
        raise EListError.CreateFmt('Invalid level (%d) for item "%s"', [Level, Trim(S)]);
      while (N <> nil) and (N.Level >= Level) do
        N := N.Parent;
      N := FNodes.AddChild(N, Copy(S, Level + 1, MaxInt));
    end;
  finally
    FNodes.EndUpdate;
    L.Free;
  end;
end;

procedure TTreeView.SaveToStream(Stream: TStream);
var
  L: TStringList;
  N: TTreeNode;
begin
  L := TStringList.Create;
  try
    for N in FNodes do
      L.Add(StringOfChar(#9, N.Level) + N.Text);
    L.SaveToStream(Stream);
  finally
    L.Free;
  end;
end;

{ ---- a list view ---- }

type
  TRowOrder = class
    List: TListView;
    Proc: TLVCompare;
    Data: PtrInt;
    function Compare(A, B: Pointer): Integer;
  end;

function TRowOrder.Compare(A, B: Pointer): Integer;
begin
  Result := 0;
  if Assigned(Proc) then
    Result := Proc(TListItem(A), TListItem(B), Data)
  else if Assigned(List.FOnCompare) then
    List.FOnCompare(List, TListItem(A), TListItem(B), Integer(Data), Result)
  else
    Result := AnsiCompareText(TListItem(A).Caption, TListItem(B).Caption);
end;

constructor TListColumn.Create(ACollection: TCollection);
begin
  FWidth := 50;
  FImageIndex := -1;
  inherited Create(ACollection);
end;

procedure TListColumn.Assign(Source: TPersistent);
var
  C: TListColumn;
begin
  if Source is TListColumn then
  begin
    C := TListColumn(Source);
    FCaption := C.FCaption;
    FWidth := C.FWidth;
    FAlignment := C.FAlignment;
    FMinWidth := C.FMinWidth;
    FMaxWidth := C.FMaxWidth;
    FAutoSize := C.FAutoSize;
    FImageIndex := C.FImageIndex;
    FTag := C.FTag;
    Changed(False);
  end
  else
    inherited Assign(Source);
end;

function TListColumn.GetDisplayName: string;
begin
  Result := FCaption;
  if Result = '' then
    Result := inherited GetDisplayName;
end;

procedure TListColumn.SetCaption(const Value: string);
begin
  FCaption := Value;
  Changed(False);
end;

procedure TListColumn.SetWidth(Value: Integer);
var
  B: TBitmap;
  L: TListView;
  I, W, C: Integer;
  S: string;
begin
  if (Value < 0) and (Collection <> nil) then
  begin
    { as wide as what is in it }
    L := TListColumns(Collection).FList;
    C := Index;
    W := 0;
    B := TBitmap.Create;
    try
      B.SetSize(1, 1);
      B.Canvas.Font.Assign(L.Font);
      if Value = ColumnHeaderWidth then
        W := B.Canvas.TextWidth(FCaption);
      for I := 0 to ax_items_count(L.Handle) - 1 do
      begin
        if C = 0 then
          S := npg_cstr(ax_item(L.Handle, I))
        else
          S := npg_cstr(ax_sub_item(L.Handle, I, C - 1));
        if B.Canvas.TextWidth(S) > W then
          W := B.Canvas.TextWidth(S);
      end;
    finally
      B.Free;
    end;
    Value := W + 14;
  end;
  FWidth := Value;
  Changed(False);
end;

procedure TListColumn.SetAlignment(Value: TAlignment);
begin
  FAlignment := Value;
  Changed(False);
end;

procedure TListColumn.SetMinWidth(Value: Integer);
begin
  FMinWidth := Value;
  Changed(False);
end;

procedure TListColumn.SetMaxWidth(Value: Integer);
begin
  FMaxWidth := Value;
  Changed(False);
end;

{ TListColumns }

constructor TListColumns.Create(AOwner: TListView);
var
  I: Integer;
  C: TListColumn;
  H: Pointer;
begin
  inherited Create(TListColumn);
  FList := AOwner;
  { an .xfm's }
  FReading := True;
  H := FList.Handle;
  for I := 0 to ax_sections_count(H) - 1 do
  begin
    C := TListColumn.Create(Self);
    C.FCaption := npg_cstr(ax_section_text(H, I));
    C.FWidth := ax_section_width(H, I);
    C.FAlignment := TAlignment(ax_section_alignment(H, I));
    C.FMinWidth := ax_section_has(H, I, 0);
    C.FMaxWidth := ax_section_has(H, I, 1);
    C.FImageIndex := ax_section_has(H, I, 2);
  end;
  FReading := False;
end;

function TListColumns.GetOwner: TPersistent;
begin
  Result := FList;
end;

function TListColumns.GetCol(Index: Integer): TListColumn;
begin
  Result := TListColumn(inherited Items[Index]);
end;

procedure TListColumns.SetCol(Index: Integer; Value: TListColumn);
begin
  Items[Index].Assign(Value);
end;

function TListColumns.Add: TListColumn;
begin
  Result := TListColumn(inherited Add);
end;

{ the user dragged a header's edge }
procedure TListColumns.Sized;
var
  I: Integer;
begin
  for I := 0 to Count - 1 do
    Items[I].FWidth := ax_section_width(FList.Handle, I);
end;

procedure TListColumns.Update(Item: TCollectionItem);
var
  I: Integer;
  H: Pointer;
  C: TListColumn;
begin
  if FReading or (FList = nil) then
    Exit;
  H := FList.Handle;
  if (Item <> nil) and (ax_sections_count(H) = Count) then
  begin
    C := TListColumn(Item);
    I := C.Index;
    ax_set_section_limits(H, I, C.FMinWidth, C.FMaxWidth);
    ax_set_section_text(H, I, PAnsiChar(C.FCaption));
    ax_set_section_width(H, I, C.FWidth);
    ax_set_section_alignment(H, I, Ord(C.FAlignment));
    Exit;
  end;
  ax_sections_clear(H);
  for I := 0 to Count - 1 do
  begin
    C := Items[I];
    ax_sections_add(H, PAnsiChar(C.FCaption), C.FWidth);
    ax_set_section_limits(H, I, C.FMinWidth, C.FMaxWidth);
    ax_set_section_alignment(H, I, Ord(C.FAlignment));
  end;
end;

{ TListItem }

constructor TListItem.Create(AOwner: TListItems);
begin
  inherited Create;
  FItems := AOwner;
  FAt := -1;
  FHint := -1;
  FStateIndex := -1;
end;

destructor TListItem.Destroy;
begin
  if (FItems <> nil) and (FAt >= 0) and not FDead then
    FItems.Drop(Self);
  FSubItems.Free;
  inherited Destroy;
end;

procedure TListItem.Assign(Source: TPersistent);
var
  I: TListItem;
begin
  if Source is TListItem then
  begin
    I := TListItem(Source);
    Caption := I.Caption;
    Data := I.Data;
    ImageIndex := I.ImageIndex;
    StateIndex := I.StateIndex;
    Checked := I.Checked;
    SubItems := I.SubItems;
  end
  else
    inherited Assign(Source);
end;

function TListItem.Ctl: Pointer;
begin
  Result := FItems.Ctl;
end;

{ where it was last seen, or looked for }
function TListItem.GetIndex: Integer;
var
  C: Pointer;
  I, N: Integer;
  O: TListItem;
begin
  if FVirt then
    Exit(FHint);
  C := Ctl;
  N := ax_items_count(C);
  if (FHint >= 0) and (FHint < N) and (ax_item_data(C, FHint) = Pointer(Self)) then
    Exit(FHint);
  for I := 0 to N - 1 do
  begin
    O := TListItem(ax_item_data(C, I));
    if O <> nil then
      O.FHint := I;
    if O = Self then
      Exit(I);
  end;
  Result := -1;
end;

function TListItem.GetCaption: string;
begin
  if FVirt then
    Exit(FCaption);
  Result := npg_cstr(ax_item(Ctl, Index));
end;

procedure TListItem.SetCaption(const Value: string);
begin
  if FVirt then
  begin
    FCaption := Value;
    Exit;
  end;
  ax_set_item(Ctl, Index, PAnsiChar(Value));
  if (FItems.FUpdates = 0) and (FItems.FList.FSortType in [stText, stBoth]) then
    FItems.FList.AlphaSort;
  FItems.FList.Changed(Self, ctText);
end;

function TListItem.GetSubItems: TStrings;
var
  I, K: Integer;
  L: TStringList;
begin
  if FSubItems = nil then
  begin
    L := TStringList.Create;
    if FVirt then
    begin
      FSubItems := L;
      Exit(L);
    end;
    K := Index;
    FSubsSent := ax_sub_items_count(Ctl, K);
    for I := 0 to FSubsSent - 1 do
      L.Add(npg_cstr(ax_sub_item(Ctl, K, I)));
    L.OnChange := SubsChanged;
    FSubItems := L;
  end;
  Result := FSubItems;
end;

procedure TListItem.SetSubItems(Value: TStrings);
begin
  if Value = nil then
    SubItems.Clear
  else
    SubItems.Assign(Value);
end;

procedure TListItem.SubsChanged(Sender: TObject);
var
  I, K: Integer;
begin
  if FDead then
    Exit;
  K := Index;
  for I := 0 to FSubItems.Count - 1 do
    ax_set_sub_item(Ctl, K, I, PAnsiChar(FSubItems[I]));
  for I := FSubItems.Count to FSubsSent - 1 do
    ax_set_sub_item(Ctl, K, I, '');
  FSubsSent := FSubItems.Count;
  FItems.FList.Changed(Self, ctText);
end;

function TListItem.GetChecked: Boolean;
begin
  Result := ax_item_checked(Ctl, Index) <> 0;
end;

procedure TListItem.SetChecked(Value: Boolean);
begin
  if Value = Checked then
    Exit;
  ax_set_item_checked(Ctl, Index, Ord(Value));
  if FVirt then
    Exit;
  if Assigned(FItems.FList.FOnItemChecked) then
    FItems.FList.FOnItemChecked(FItems.FList, Self);
  FItems.FList.Changed(Self, ctState);
end;

function TListItem.GetSelected: Boolean;
begin
  Result := ax_selected(Ctl, Index) <> 0;
end;

procedure TListItem.SetSelected(Value: Boolean);
begin
  if Value <> Selected then
  begin
    ax_set_selected(Ctl, Index, Ord(Value));
    FItems.FList.SelChanged;
  end;
end;

function TListItem.GetFocused: Boolean;
begin
  Result := ax_item_index(Ctl) = Index;
end;

procedure TListItem.SetFocused(Value: Boolean);
begin
  if Value then
    FItems.FList.ItemFocused := Self;
end;

function TListItem.GetImageIndex: Integer;
begin
  if FVirt then
    Exit(FImage);
  Result := ax_item_image(Ctl, Index);
end;

procedure TListItem.SetImageIndex(Value: Integer);
begin
  if FVirt then
    FImage := Value
  else
    ax_set_item_image(Ctl, Index, Value);
end;

function TListItem.GetListView: TListView;
begin
  Result := FItems.FList;
end;

procedure TListItem.Delete;
begin
  if FVirt then
    FItems.Count := FItems.Count - 1
  else if not FDead then
    Free;
end;

function TListItem.DisplayRect(Code: TDisplayCode): TRect;
begin
  Result := PlaceOf(Ctl, Index, Ord(Code));
end;

function TListItem.EditCaption: Boolean;
begin
  Result := ax_item_edit(Ctl, Index) <> 0;
end;

procedure TListItem.CancelEdit;
begin
  if ax_item_editing(Ctl) = Index then
    ax_item_edit_end(Ctl, 0);
end;

procedure TListItem.MakeVisible(PartialOK: Boolean);
begin
  ax_show_item(Ctl, Index);
end;

{ TListItemsEnumerator }

constructor TListItemsEnumerator.Create(AItems: TListItems);
begin
  inherited Create;
  FItems := AItems;
  FAt := -1;
end;

function TListItemsEnumerator.GetCurrent: TListItem;
begin
  Result := FItems[FAt];
end;

function TListItemsEnumerator.MoveNext: Boolean;
begin
  Inc(FAt);
  Result := FAt < FItems.Count;
end;

{ TListItems }

constructor TListItems.Create(AOwner: TListView);
begin
  inherited Create;
  FList := AOwner;
  FObjs := TList.Create;
end;

destructor TListItems.Destroy;
var
  I: TListItem;
begin
  while FObjs.Count > 0 do
  begin
    I := TListItem(FObjs[FObjs.Count - 1]);
    ax_set_item_data(Ctl, I.Index, nil);
    Forget(I);
    I.Free;
  end;
  FObjs.Free;
  FTemp.Free;
  FShown.Free;
  inherited Destroy;
end;

{ an OwnerData list's row, as OnData tells it }
function TListItems.Fetch(var I: TListItem; Index: Integer): TListItem;
begin
  if I = nil then
  begin
    I := TListItem.Create(Self);
    I.FVirt := True;
  end;
  I.FHint := Index;
  I.FCaption := '';
  I.FImage := -1;
  I.FData := nil;
  I.FStateIndex := -1;
  if I.FSubItems <> nil then
    I.FSubItems.Clear;
  Result := I;
  if Assigned(FList.FOnData) then
    FList.FOnData(FList, I);
end;

procedure TListItems.SetCount(Value: Integer);
begin
  if FList.OwnerData then
    ax_set_items_count(Ctl, Value);
end;

function TListItems.Ctl: Pointer;
begin
  Result := FList.Handle;
end;

procedure TListItems.Forget(I: TListItem);
var
  L: TListItem;
begin
  I.FDead := True;
  if Assigned(FList.FOnDeletion) then
    FList.FOnDeletion(FList, I);
  if FList.FSelNow <> nil then
    FList.FSelNow.Remove(I);
  L := TListItem(FObjs[FObjs.Count - 1]);
  FObjs[I.FAt] := L;
  L.FAt := I.FAt;
  FObjs.Delete(FObjs.Count - 1);
end;

procedure TListItems.Drop(I: TListItem);
var
  K: Integer;
begin
  Forget(I);
  K := I.Index;
  if K >= 0 then
    ax_items_delete(Ctl, K);
end;

procedure TListItems.Assign(Source: TPersistent);
var
  I: Integer;
begin
  if Source is TListItems then
  begin
    if Source = Self then
      Exit;
    BeginUpdate;
    try
      Clear;
      for I := 0 to TListItems(Source).Count - 1 do
        Add.Assign(TListItems(Source)[I]);
    finally
      EndUpdate;
    end;
  end
  else
    inherited Assign(Source);
end;

function TListItems.GetCount: Integer;
begin
  Result := ax_items_count(Ctl);
end;

function TListItems.GetItem(Index: Integer): TListItem;
var
  C: Pointer;
begin
  C := Ctl;
  if (Index < 0) or (Index >= ax_items_count(C)) then
    raise EListError.CreateFmt('List index out of bounds (%d)', [Index]);
  if ax_owner_data(C) <> 0 then
    Exit(Fetch(FTemp, Index));
  Result := TListItem(ax_item_data(C, Index));
  if Result = nil then
  begin
    Result := TListItem.Create(Self);
    Result.FAt := FObjs.Add(Result);
    ax_set_item_data(C, Index, Result);
  end;
  Result.FHint := Index;
end;

procedure TListItems.SetItem(Index: Integer; Value: TListItem);
begin
  GetItem(Index).Assign(Value);
end;

function TListItems.Add: TListItem;
begin
  Result := Insert(Count);
end;

function TListItems.AddItem(Item: TListItem; Index: Integer): TListItem;
begin
  if Index < 0 then
    Index := Count;
  Result := Insert(Index);
  if Item <> nil then
    Result.Assign(Item);
end;

function TListItems.Insert(Index: Integer): TListItem;
var
  C: Pointer;
begin
  C := Ctl;
  if (Index < 0) or (Index > ax_items_count(C)) then
    Index := ax_items_count(C);
  if ax_owner_data(C) <> 0 then
  begin
    Count := Count + 1;
    Exit(GetItem(Index));
  end;
  ax_items_insert(C, Index, '');
  Result := GetItem(Index);
  if Assigned(FList.FOnInsert) then
    FList.FOnInsert(FList, Result);
end;

procedure TListItems.Delete(Index: Integer);
begin
  if FList.OwnerData then
    Count := Count - 1
  else
    GetItem(Index).Free;
end;

procedure TListItems.Clear;
var
  K: Integer;
  I: TListItem;
  C: Pointer;
begin
  C := Ctl;
  if ax_owner_data(C) <> 0 then
  begin
    Count := 0;
    Exit;
  end;
  for K := 0 to ax_items_count(C) - 1 do
  begin
    if Assigned(FList.FOnDeletion) then
      I := GetItem(K)
    else
      I := TListItem(ax_item_data(C, K));
    if I <> nil then
    begin
      I.FHint := K;
      Forget(I);
      ax_set_item_data(C, K, nil);
      I.Free;
    end;
  end;
  ax_items_clear(C);
end;

procedure TListItems.BeginUpdate;
begin
  Inc(FUpdates);
end;

procedure TListItems.EndUpdate;
begin
  if FUpdates > 0 then
    Dec(FUpdates);
  if (FUpdates = 0) and (FList.FSortType <> stNone) then
    FList.AlphaSort;
end;

function TListItems.IndexOf(Value: TListItem): Integer;
begin
  Result := -1;
  if (Value <> nil) and (Value.FItems = Self) then
    Result := Value.Index;
end;

function TListItems.GetEnumerator: TListItemsEnumerator;
begin
  Result := TListItemsEnumerator.Create(Self);
end;

{ TListView }

constructor TListView.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FListItems := TListItems.Create(Self);
  FSelNow := TList.Create;
  FHideSelection := True;
  FColumnClick := True;
  FShowColumnHeaders := True;
end;

destructor TListView.Destroy;
begin
  FListItems.Free;
  FListItems := nil;
  if FColumns <> nil then
    FColumns.FList := nil;
  FColumns.Free;
  FSelNow.Free;
  inherited Destroy;
end;

procedure TListView.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  ax_set_items_editable(Handle, Ord(not FReadOnly));
  TellDraws;
end;

procedure TListView.SetReadOnly(Value: Boolean);
begin
  FReadOnly := Value;
  ax_set_items_editable(Handle, Ord(not FReadOnly));
end;

function TListView.IsEditing: Boolean;
begin
  Result := ax_item_editing(Handle) >= 0;
end;

procedure TListView.SetOwnerDraw(Value: Boolean);
begin
  FOwnerDraw := Value;
  TellDraws;
end;

procedure TListView.SetOnDrawItem(const Value: TLVDrawItemEvent);
begin
  FOnDrawItem := Value;
  TellDraws;
end;

procedure TListView.SetOnCustomDraw(const Value: TLVCustomDrawEvent);
begin
  FOnCustomDraw := Value;
  TellDraws;
end;

procedure TListView.SetOnCustomDrawItem(const Value: TLVCustomDrawItemEvent);
begin
  FOnCustomDrawItem := Value;
  TellDraws;
end;

procedure TListView.SetOnCustomDrawSubItem(const Value: TLVCustomDrawSubItemEvent);
begin
  FOnCustomDrawSubItem := Value;
  TellDraws;
end;

procedure TListView.SetOnAdvancedCustomDraw(const Value: TLVAdvancedCustomDrawEvent);
begin
  FOnAdvancedCustomDraw := Value;
  TellDraws;
end;

procedure TListView.SetOnAdvancedCustomDrawItem(const Value: TLVAdvancedCustomDrawItemEvent);
begin
  FOnAdvancedCustomDrawItem := Value;
  TellDraws;
end;

procedure TListView.TellDraws;
var
  W: Integer;
begin
  if NCBind = nil then
    Exit;
  W := 0;
  if Assigned(FOnCustomDraw) or Assigned(FOnAdvancedCustomDraw) then
    W := W or idView;
  if Assigned(FOnCustomDrawItem) or Assigned(FOnAdvancedCustomDrawItem) or (FOwnerDraw and Assigned(FOnDrawItem)) then
    W := W or idItems;
  if Assigned(FOnCustomDrawSubItem) then
    W := W or idCells;
  if Assigned(FOnAdvancedCustomDraw) or Assigned(FOnAdvancedCustomDrawItem) then
    W := W or idAfter;
  npg_view_draws(NCBind, W);
end;

procedure TListView.DrawAsked(Query: Pointer);
var
  Q: PDrawQuery;
  R: TRect;
  Was: TLookWas;
  I: TListItem;
  S: TCustomDrawState;
  O: TOwnerDrawStateType;
  Own: TOwnerDrawState;
  Rest: Boolean;
begin
  Q := Query;
  if not LookBegin(Self, Canvas, Q, R, Was) then
    Exit;
  Rest := True;
  try
    if Q^.Item < 0 then
    begin
      if Assigned(FOnCustomDraw) and (Q^.State and odAfter = 0) then
        FOnCustomDraw(Self, R, Rest);
      if Assigned(FOnAdvancedCustomDraw) and Rest then
        FOnAdvancedCustomDraw(Self, R, LookStage(Q^.State), Rest);
    end
    else
    begin
      I := FListItems[Q^.Item];
      S := LookState(Q^.State);
      if Q^.Sub > 0 then
      begin
        if Assigned(FOnCustomDrawSubItem) then
          FOnCustomDrawSubItem(Self, I, Q^.Sub, S, Rest);
      end
      else if FOwnerDraw and Assigned(FOnDrawItem) and (Q^.State and odAfter = 0) then
      begin
        Own := [];
        for O := odSelected to odFocused do
          if Q^.State and (1 shl Ord(O)) <> 0 then
            Include(Own, O);
        Rest := False;
        FOnDrawItem(Self, I, R, Own);
      end
      else
      begin
        if Assigned(FOnCustomDrawItem) and (Q^.State and odAfter = 0) then
          FOnCustomDrawItem(Self, I, S, Rest);
        if Assigned(FOnAdvancedCustomDrawItem) and Rest then
          FOnAdvancedCustomDrawItem(Self, I, S, LookStage(Q^.State), Rest);
      end;
    end;
  finally
    LookEnd(Self, Canvas, Q, Was, Rest);
  end;
end;

procedure TListView.EditAsked(Query: Pointer);
var
  Q: PEditQuery;
  I: TListItem;
  May: Boolean;
  S: string;
begin
  Q := Query;
  if (Q^.Item < 0) or (Q^.Item >= FListItems.Count) then
  begin
    Q^.Answer := 0;
    Exit;
  end;
  I := FListItems[Q^.Item];
  if Q^.What = ieBegin then
  begin
    May := True;
    if Assigned(FOnEditing) then
      FOnEditing(Self, I, May);
    Q^.Answer := Ord(May);
  end
  else if Q^.What = ieEnd then
  begin
    S := npg_find_text;
    Q^.Answer := 0;
    if Assigned(FOnEdited) then
      FOnEdited(Self, I, S);
    { (an OwnerData list has no texts: OnEdited keeps it) }
    if not OwnerData and (FListItems.FObjs.IndexOf(I) >= 0) then
      I.Caption := S;
  end
  else if Assigned(FOnCancelEdit) then
    FOnCancelEdit(Self, I);
end;

function TListView.NPEvent(Event: Integer; Key: Pointer = nil): Integer;
type
  { gxpgui.c's: what is asked, the first row, the last, the answer }
  TItemsQuery = record
    What, First, Last, Answer: Integer;
  end;
var
  I: Integer;
  Q: ^TItemsQuery;
  R: TListItem;
begin
  Result := 1;
  if FListItems = nil then
    Exit;
  case Event of
    leSelect: SelChanged;
    leItemsQuery:
      if Key <> nil then
      begin
        Q := Key;
        case Q^.What of
          iqData:
            begin
              R := FListItems.Fetch(FListItems.FShown, Q^.First);
              ax_set_item(Handle, Q^.First, PAnsiChar(R.FCaption));
              if R.FImage >= 0 then
                ax_set_item_image(Handle, Q^.First, R.FImage);
              if R.FSubItems <> nil then
                for I := 0 to R.FSubItems.Count - 1 do
                  ax_set_sub_item(Handle, Q^.First, I, PAnsiChar(R.FSubItems[I]));
            end;
          iqHint:
            if Assigned(FOnDataHint) then
              FOnDataHint(Self, Q^.First, Q^.Last);
          iqFind: Q^.Answer := OwnerFind(ifPartialString, npg_find_text, nil, Q^.First, True);
        end;
      end;
    leChecked:
      begin
        I := ax_ticked_item(Handle);
        if (I >= 0) and (I < FListItems.Count) then
        begin
          if Assigned(FOnItemChecked) then
            FOnItemChecked(Self, FListItems[I]);
          Changed(FListItems[I], ctState);
        end;
      end;
    leColumn:
      begin
        I := ax_clicked_section(Handle);
        if FColumnClick and Assigned(FOnColumnClick) and (I >= 0) and (I < Columns.Count) then
          FOnColumnClick(Self, Columns[I]);
      end;
    leItemDraw:
      if Key <> nil then
        DrawAsked(Key);
    leItemEdit:
      if Key <> nil then
        EditAsked(Key);
    leColumnSized:
      if FColumns <> nil then
        FColumns.Sized;
  else
    Result := inherited NPEvent(Event, Key);
  end;
end;

procedure TListView.Changed(Item: TListItem; Change: TItemChange);
begin
  if Assigned(FOnLVChange) then
    FOnLVChange(Self, Item, Change);
end;

procedure TListView.SelChanged;
var
  C: Pointer;
  Now, Was: TList;
  I: Integer;

  procedure Tell(Item: TListItem; AOn: Boolean);
  begin
    { (a handler may have deleted it) }
    if FListItems.FObjs.IndexOf(Item) < 0 then
      Exit;
    if Assigned(FOnSelectItem) then
      FOnSelectItem(Self, Item, AOn);
    if FListItems.FObjs.IndexOf(Item) >= 0 then
      Changed(Item, ctState);
  end;

begin
  if OwnerData then
  begin
    VirtChanged;
    Exit;
  end;
  if not Assigned(FOnSelectItem) and not Assigned(FOnLVChange) then
  begin
    FSelNow.Clear;
    Exit;
  end;
  C := Handle;
  Now := TList.Create;
  if ax_multi_select(C) <> 0 then
  begin
    for I := 0 to ax_items_count(C) - 1 do
      if ax_selected(C, I) <> 0 then
        Now.Add(FListItems[I]);
  end
  else if ax_item_index(C) >= 0 then
    Now.Add(FListItems[ax_item_index(C)]);
  Was := FSelNow;
  FSelNow := Now;
  try
    for I := 0 to Was.Count - 1 do
      if FSelNow.IndexOf(Was[I]) < 0 then
        Tell(TListItem(Was[I]), False);
    I := 0;
    while I < FSelNow.Count do
    begin
      if Was.IndexOf(FSelNow[I]) < 0 then
      begin
        Was.Add(FSelNow[I]);
        Tell(TListItem(FSelNow[I]), True);
      end;
      Inc(I);
    end;
  finally
    Was.Free;
  end;
end;

{ SelChanged of an OwnerData list: its rows are numbers }
procedure TListView.VirtChanged;
var
  C: Pointer;
  Now, Was: array of Integer;
  I, N: Integer;

  { those of A that are not in B, both in order: side by side at once, or each }
  procedure Tell(const A, B: array of Integer; AOn: Boolean);
  var
    K, J, F: Integer;

    procedure One(R: Integer);
    begin
      if R >= FListItems.Count then
        Exit;
      if Assigned(FOnSelectItem) then
        FOnSelectItem(Self, FListItems[R], AOn);
      if Assigned(FOnLVChange) and (R < FListItems.Count) then
        Changed(FListItems[R], ctState);
    end;

    procedure Run(R1, R2: Integer);
    var
      R: Integer;
    begin
      if (R2 > R1) and Assigned(FOnDataStateChange) then
      begin
        if AOn then
          FOnDataStateChange(Self, R1, R2, [], [isSelected])
        else
          FOnDataStateChange(Self, R1, R2, [isSelected], []);
      end
      else
        for R := R1 to R2 do
          One(R);
    end;

  begin
    J := 0;
    F := -1;
    for K := 0 to High(A) do
    begin
      while (J <= High(B)) and (B[J] < A[K]) do
        Inc(J);
      if (J <= High(B)) and (B[J] = A[K]) then
        Continue;
      if F < 0 then
        F := A[K];
      if (K = High(A)) or (A[K + 1] <> A[K] + 1) or (J <= High(B)) and (B[J] = A[K] + 1) then
      begin
        Run(F, A[K]);
        F := -1;
      end;
    end;
  end;

begin
  Was := FVirtNow;
  FVirtNow := nil;
  if not Assigned(FOnSelectItem) and not Assigned(FOnLVChange) and not Assigned(FOnDataStateChange) then
    Exit;
  C := Handle;
  if ax_multi_select(C) <> 0 then
  begin
    SetLength(Now, ax_sel_count(C));
    N := 0;
    I := 0;
    while N < Length(Now) do
    begin
      if ax_selected(C, I) <> 0 then
      begin
        Now[N] := I;
        Inc(N);
      end;
      Inc(I);
    end;
  end
  else if ax_item_index(C) >= 0 then
  begin
    SetLength(Now, 1);
    Now[0] := ax_item_index(C);
  end;
  FVirtNow := Now;
  Tell(Was, Now, False);
  Tell(Now, Was, True);
end;

function TListView.GetOwnerData: Boolean;
begin
  Result := ax_owner_data(Handle) <> 0;
end;

procedure TListView.SetOwnerData(Value: Boolean);
begin
  if Value = OwnerData then
    Exit;
  FListItems.Clear;
  FVirtNow := nil;
  ax_set_owner_data(Handle, Ord(Value));
end;

procedure TListView.UpdateItems(FirstIndex, LastIndex: Integer);
begin
  Invalidate;
end;

{ -1: none }
function TListView.OwnerFind(Find: TItemFind; const S: string; Data: Pointer; StartIndex: Integer; Wrap: Boolean): Integer;
begin
  Result := -1;
  if Assigned(FOnDataFind) then
    FOnDataFind(Self, Find, S, Point(0, 0), Data, StartIndex, sdAll, Wrap, Result);
end;

function TListView.GetListItems: TListItems;
begin
  Result := FListItems;
end;

procedure TListView.SetListItems(Value: TListItems);
begin
  FListItems.Assign(Value);
end;

function TListView.GetColumns: TListColumns;
begin
  if FColumns = nil then
    FColumns := TListColumns.Create(Self);
  Result := FColumns;
end;

procedure TListView.SetColumns(Value: TListColumns);
begin
  Columns.Assign(Value);
end;

function TListView.GetSelection: TListItem;
begin
  Result := GetNextItem(nil, sdAll, [isSelected]);
end;

procedure TListView.SetSelection(Value: TListItem);
var
  I: Integer;
begin
  if ax_multi_select(Handle) <> 0 then
    for I := 0 to FListItems.Count - 1 do
      ax_set_selected(Handle, I, 0);
  if Value = nil then
    ax_set_item_index(Handle, -1)
  else
  begin
    ax_set_item_index(Handle, Value.Index);
    ax_set_selected(Handle, Value.Index, 1);
  end;
  SelChanged;
end;

function TListView.GetItemFocused: TListItem;
begin
  Result := nil;
  if (ax_item_index(Handle) >= 0) and (ax_item_index(Handle) < FListItems.Count) then
    Result := FListItems[ax_item_index(Handle)];
end;

procedure TListView.SetItemFocused(Value: TListItem);
begin
  ax_set_item_index(Handle, FListItems.IndexOf(Value));
  SelChanged;
end;

function TListView.GetItemIndex: Integer;
begin
  Result := FListItems.IndexOf(Selected);
end;

procedure TListView.SetItemIndex(Value: Integer);
begin
  if Value < 0 then
    Selected := nil
  else
    Selected := FListItems[Value];
end;

function TListView.GetSelCount: Integer;
begin
  Result := ax_sel_count(Handle);
end;

function TListView.GetTopItem: TListItem;
begin
  Result := nil;
  if FListItems.Count > 0 then
    Result := FListItems[ax_top_index(Handle)];
end;

function TListView.GetViewStyle: TViewStyle;
begin
  Result := TViewStyle(ax_view_style(Handle));
end;

procedure TListView.SetViewStyle(Value: TViewStyle);
begin
  ax_set_view_style(Handle, Ord(Value));
  ShowImages;
end;

function TListView.GetCheckboxes: Boolean;
begin
  Result := ax_check_boxes(Handle) <> 0;
end;

procedure TListView.SetCheckboxes(Value: Boolean);
begin
  ax_set_check_boxes(Handle, Ord(Value));
end;

function TListView.GetRowSelect: Boolean;
begin
  Result := ax_row_select(Handle) <> 0;
end;

procedure TListView.SetRowSelect(Value: Boolean);
begin
  ax_set_row_select(Handle, Ord(Value));
end;

function TListView.GetGridLines: Boolean;
begin
  Result := ax_grid_lines(Handle) <> 0;
end;

procedure TListView.SetGridLines(Value: Boolean);
begin
  ax_set_grid_lines(Handle, Ord(Value));
end;

function TListView.GetMultiSelect: Boolean;
begin
  Result := ax_multi_select(Handle) <> 0;
end;

procedure TListView.SetMultiSelect(Value: Boolean);
begin
  ax_set_multi_select(Handle, Ord(Value));
end;

{ (one place for a row's picture: the large ones as icons are shown) }
procedure TListView.ShowImages;
begin
  if (ViewStyle = vsIcon) and (FLargeImages <> nil) then
    ax_set_images(Handle, ImagesOf(FLargeImages))
  else if (FSmallImages <> nil) or (FLargeImages <> nil) then
    ax_set_images(Handle, ImagesOf(FSmallImages));
end;

procedure TListView.SetSmallImages(Value: TImageList);
begin
  FSmallImages := Value;
  if Value = nil then
    ax_set_images(Handle, nil);
  ShowImages;
end;

procedure TListView.SetLargeImages(Value: TImageList);
begin
  FLargeImages := Value;
  if Value = nil then
    ax_set_images(Handle, nil);
  ShowImages;
end;

procedure TListView.SetSortType(Value: TSortType);
begin
  FSortType := Value;
  if Value <> stNone then
    AlphaSort;
end;

procedure TListView.SortBy(Proc: TLVCompare; Data: PtrInt);
var
  L: TList;
  O: TRowOrder;
  I: Integer;
  Order: array of Integer;
begin
  if (FListItems.Count < 2) or OwnerData then
    Exit;
  L := TList.Create;
  O := TRowOrder.Create;
  try
    for I := 0 to FListItems.Count - 1 do
      L.Add(FListItems[I]);
    O.List := Self;
    O.Proc := Proc;
    O.Data := Data;
    SortObjects(L, O.Compare);
    SetLength(Order, L.Count);
    for I := 0 to L.Count - 1 do
      Order[I] := TListItem(L[I]).FHint;
    ax_items_order(Handle, @Order[0]);
    for I := 0 to L.Count - 1 do
      TListItem(L[I]).FHint := I;
  finally
    O.Free;
    L.Free;
  end;
end;

function TListView.AlphaSort: Boolean;
begin
  Result := True;
  SortBy(nil, 0);
end;

function TListView.CustomSort(SortProc: TLVCompare; Data: PtrInt): Boolean;
begin
  Result := True;
  SortBy(SortProc, Data);
end;

procedure TListView.Clear;
begin
  FListItems.Clear;
end;

procedure TListView.ClearSelection;
begin
  Selected := nil;
end;

procedure TListView.SelectAll;
var
  I: Integer;
begin
  if not MultiSelect then
    Exit;
  for I := 0 to FListItems.Count - 1 do
    ax_set_selected(Handle, I, 1);
  SelChanged;
end;

procedure TListView.DeleteSelected;
var
  I: Integer;
begin
  for I := FListItems.Count - 1 downto 0 do
    if ax_selected(Handle, I) <> 0 then
      FListItems.Delete(I);
end;

function TListView.FindCaption(StartIndex: Integer; const Value: string; Partial, Inclusive, Wrap: Boolean): TListItem;
var
  I, K, N: Integer;
  S: string;
begin
  Result := nil;
  N := FListItems.Count;
  if not Inclusive then
    Inc(StartIndex);
  if OwnerData and Assigned(FOnDataFind) then
  begin
    if Partial then
      I := OwnerFind(ifPartialString, Value, nil, StartIndex, Wrap)
    else
      I := OwnerFind(ifExactString, Value, nil, StartIndex, Wrap);
    if (I >= 0) and (I < N) then
      Result := FListItems[I];
    Exit;
  end;
  for K := 0 to N - 1 do
  begin
    I := StartIndex + K;
    if I >= N then
    begin
      if not Wrap then
        Exit;
      I := I mod N;
    end;
    if I < 0 then
      Continue;
    S := npg_cstr(ax_item(Handle, I));
    if Partial then
      S := Copy(S, 1, Length(Value));
    if AnsiCompareText(S, Value) = 0 then
      Exit(FListItems[I]);
  end;
end;

function TListView.FindData(StartIndex: Integer; Value: Pointer; Inclusive, Wrap: Boolean): TListItem;
var
  I, K, N: Integer;
begin
  Result := nil;
  N := FListItems.Count;
  if not Inclusive then
    Inc(StartIndex);
  if OwnerData and Assigned(FOnDataFind) then
  begin
    I := OwnerFind(ifData, '', Value, StartIndex, Wrap);
    if (I >= 0) and (I < N) then
      Result := FListItems[I];
    Exit;
  end;
  for K := 0 to N - 1 do
  begin
    I := StartIndex + K;
    if I >= N then
    begin
      if not Wrap then
        Exit;
      I := I mod N;
    end;
    if (I >= 0) and (FListItems[I].Data = Value) then
      Exit(FListItems[I]);
  end;
end;

function TListView.GetItemAt(X, Y: Integer): TListItem;
var
  I: Integer;
begin
  Result := nil;
  I := ax_item_at_pos(Handle, X, Y);
  if (I >= 0) and (I < FListItems.Count) then
    Result := FListItems[I];
end;

function TListView.GetNextItem(StartItem: TListItem; Direction: TSearchDirection; States: TItemStates): TListItem;
var
  I, By: Integer;
begin
  Result := nil;
  By := 1;
  if Direction in [sdAbove, sdLeft] then
    By := -1;
  if StartItem <> nil then
    I := StartItem.Index + By
  else if By > 0 then
    I := 0
  else
    I := FListItems.Count - 1;
  while (I >= 0) and (I < FListItems.Count) do
  begin
    if (States * [isSelected, isFocused] = []) or (isSelected in States) and (ax_selected(Handle, I) <> 0) or
      (isFocused in States) and (ax_item_index(Handle) = I) then
      Exit(FListItems[I]);
    I := I + By;
  end;
end;

{ ---- a status bar ---- }

constructor TStatusPanel.Create(ACollection: TCollection);
begin
  FWidth := 50;
  FBevel := pbLowered;
  inherited Create(ACollection);
end;

procedure TStatusPanel.Assign(Source: TPersistent);
begin
  if Source is TStatusPanel then
  begin
    FText := TStatusPanel(Source).FText;
    FWidth := TStatusPanel(Source).FWidth;
    FAlignment := TStatusPanel(Source).FAlignment;
    FBevel := TStatusPanel(Source).FBevel;
    FStyle := TStatusPanel(Source).FStyle;
    Changed(False);
  end
  else
    inherited Assign(Source);
end;

function TStatusPanel.GetDisplayName: string;
begin
  Result := FText;
  if Result = '' then
    Result := inherited GetDisplayName;
end;

procedure TStatusPanel.SetText(const Value: string);
begin
  if Value <> FText then
  begin
    FText := Value;
    Changed(False);
  end;
end;

procedure TStatusPanel.SetWidth(Value: Integer);
begin
  if Value <> FWidth then
  begin
    FWidth := Value;
    Changed(False);
  end;
end;

procedure TStatusPanel.SetAlignment(Value: TAlignment);
begin
  FAlignment := Value;
  Changed(False);
end;

procedure TStatusPanel.SetBevel(Value: TStatusPanelBevel);
begin
  FBevel := Value;
  Changed(False);
end;

procedure TStatusPanel.SetStyle(Value: TStatusPanelStyle);
begin
  FStyle := Value;
  Changed(False);
end;

{ TStatusPanels }

constructor TStatusPanels.Create(AOwner: TStatusBar);
var
  I: Integer;
  P: TStatusPanel;
  H: Pointer;
begin
  inherited Create(TStatusPanel);
  FBar := AOwner;
  { an .xfm's }
  FReading := True;
  H := FBar.Handle;
  for I := 0 to ax_panels_count(H) - 1 do
  begin
    P := TStatusPanel.Create(Self);
    P.FText := npg_cstr(ax_panel_text(H, I));
    P.FWidth := ax_panel_width(H, I);
    P.FAlignment := TAlignment(ax_panel_alignment(H, I));
    if ax_panel_bevel(H, I) = 0 then
      P.FBevel := pbNone;
    if ax_panel_owner_draw(H, I) <> 0 then
      P.FStyle := psOwnerDraw;
  end;
  FReading := False;
end;

function TStatusPanels.GetOwner: TPersistent;
begin
  Result := FBar;
end;

function TStatusPanels.GetPanel(Index: Integer): TStatusPanel;
begin
  Result := TStatusPanel(inherited Items[Index]);
end;

procedure TStatusPanels.SetPanel(Index: Integer; Value: TStatusPanel);
begin
  Items[Index].Assign(Value);
end;

function TStatusPanels.Add: TStatusPanel;
begin
  Result := TStatusPanel(inherited Add);
end;

function TStatusPanels.Insert(Index: Integer): TStatusPanel;
begin
  Result := TStatusPanel(inherited Insert(Index));
end;

procedure TStatusPanels.Update(Item: TCollectionItem);
var
  I: Integer;
  H: Pointer;

  procedure Show(At: Integer; P: TStatusPanel);
  begin
    ax_set_panel_text(H, At, PAnsiChar(P.FText));
    ax_set_panel_width(H, At, P.FWidth);
    ax_set_panel_alignment(H, At, Ord(P.FAlignment));
    ax_set_panel_bevel(H, At, Ord(P.FBevel <> pbNone));
    ax_set_panel_owner_draw(H, At, Ord(P.FStyle = psOwnerDraw));
  end;

begin
  if FReading or (FBar = nil) then
    Exit;
  H := FBar.Handle;
  if (Item <> nil) and (ax_panels_count(H) = Count) then
  begin
    Show(Item.Index, TStatusPanel(Item));
    Exit;
  end;
  ax_panels_clear(H);
  for I := 0 to Count - 1 do
  begin
    ax_panels_add(H, Items[I].FWidth);
    Show(I, Items[I]);
  end;
end;

{ TStatusBar }

constructor TStatusBar.Create(AOwner: TComponent);
begin
  FCanvas := TCanvas.Create;
  inherited Create(AOwner);
end;

procedure TStatusBar.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  npg_canvas_attach(ABind, FCanvas.Handle);
end;

procedure TStatusBar.DrawPanel(Panel: TStatusPanel; const Rect: TRect);
begin
  if Assigned(FOnDrawPanel) then
    FOnDrawPanel(Self, Panel, Rect);
end;

procedure TStatusBar.DrawOne(Index: Integer; Rect: TRect; State: TOwnerDrawState);
begin
  if Index < Panels.Count then
    DrawPanel(Panels[Index], Rect);
end;

procedure TStatusBar.SetAutoHint(Value: Boolean);
begin
  if Value = FAutoHint then
    Exit;
  FAutoHint := Value;
  if Value then
    NPHintBars.Add(Self)
  else
    NPHintBars.Remove(Self);
end;

function TStatusBar.NPEvent(Event: Integer; Key: Pointer = nil): Integer;
begin
  if Event = leDrawItem then
  begin
    NPDrawItem(Self, FCanvas, DrawOne);
    Exit(1);
  end;
  if Event <> neHint then
  begin
    Result := inherited NPEvent(Event, Key);
    Exit;
  end;
  Result := 1;
  if SimplePanel or (Panels.Count = 0) then
    SimpleText := NPHintText
  else
    Panels[0].Text := NPHintText;
end;

destructor TStatusBar.Destroy;
begin
  if NPHintBars <> nil then
    NPHintBars.Remove(Self);
  if FPanels <> nil then
    FPanels.FBar := nil;
  FPanels.Free;
  inherited Destroy;
  FCanvas.Free;
end;

function TStatusBar.GetPanels: TStatusPanels;
begin
  if FPanels = nil then
    FPanels := TStatusPanels.Create(Self);
  Result := FPanels;
end;

procedure TStatusBar.SetPanels(Value: TStatusPanels);
begin
  Panels.Assign(Value);
end;

function TStatusBar.GetSimplePanel: Boolean;
begin
  Result := ax_simple_panel(Handle) <> 0;
end;

procedure TStatusBar.SetSimplePanel(Value: Boolean);
begin
  ax_set_simple_panel(Handle, Ord(Value));
end;

function TStatusBar.GetSizeGrip: Boolean;
begin
  Result := ax_size_grip(Handle) <> 0;
end;

procedure TStatusBar.SetSizeGrip(Value: Boolean);
begin
  ax_set_size_grip(Handle, Ord(Value));
end;
