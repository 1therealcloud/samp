unit Main;

interface

uses
  Windows, Messages, SysUtils, Variants, Classes, Graphics, Controls, Forms,
  Dialogs, Menus, StdCtrls, ComCtrls, ToolWin, ImgList, ExtCtrls, IniFiles,
  Registry, ShellAPI, SynEdit, SynEditTypes, SynEditHighlighter,
  SynHighlighterCpp, SynEditMiscClasses, SynEditSearch, SynEditRegexSearch,
  SynCompletionProposal, SynEditMiscProcs;

type
  TfmMain = class(TForm)
    mmMenu: TMainMenu;
    miFile: TMenuItem;
    miOpen: TMenuItem;
    miSave: TMenuItem;
    miSaveAs: TMenuItem;
    miExit: TMenuItem;
    N1: TMenuItem;
    miBuild: TMenuItem;
    miCompile: TMenuItem;
    miCompileRun: TMenuItem;
    miHelp: TMenuItem;
    miHelpTopics: TMenuItem;
    miAbout: TMenuItem;
    N2: TMenuItem;
    N3: TMenuItem;
    miClose: TMenuItem;
    sbMain: TStatusBar;
    miOptions: TMenuItem;
    miFont: TMenuItem;
    miEdit: TMenuItem;
    miCut: TMenuItem;
    miCopy: TMenuItem;
    miPaste: TMenuItem;
    miDelete: TMenuItem;
    N4: TMenuItem;
    miFind: TMenuItem;
    miFindNext: TMenuItem;
    N5: TMenuItem;
    miUndo: TMenuItem;
    miReplace: TMenuItem;
    miGoto: TMenuItem;
    N6: TMenuItem;
    miSelectAll: TMenuItem;
    miNew: TMenuItem;
    pmMain: TPopupMenu;
    piUndo: TMenuItem;
    piCut: TMenuItem;
    piCopy: TMenuItem;
    piPaste: TMenuItem;
    piDelete: TMenuItem;
    N7: TMenuItem;
    N8: TMenuItem;
    piSelectAll: TMenuItem;
    N9: TMenuItem;
    miRunOptions: TMenuItem;
    tbMain: TToolBar;
    tbNew: TToolButton;
    tbOpen: TToolButton;
    tbSave: TToolButton;
    tbSpace1: TToolButton;
    tbCompile: TToolButton;
    tbCompileRun: TToolButton;
    tbSpace2: TToolButton;
    tbHelpTopics: TToolButton;
    ilToolbar: TImageList;
    moCode: TSynEdit;
    shCpp: TSynCppSyn;
    SynEditSearch: TSynEditSearch;
    tbFind: TToolButton;
    tbFindNext: TToolButton;
    tbFindPrev: TToolButton;
    tbReplace: TToolButton;
    ToolButton5: TToolButton;
    SynEditRegexSearch: TSynEditRegexSearch;
    miFindPrev: TMenuItem;
    miAssoc: TMenuItem;
    lbFunctions: TListBox;
    spLitter: TSplitter;
    miShowFunctionList: TMenuItem;
    scpCode: TSynCompletionProposal;
    scpParams: TSynCompletionProposal;
    procedure miExitClick(Sender: TObject);
    procedure miSaveAsClick(Sender: TObject);
    procedure miSaveClick(Sender: TObject);
    procedure miOpenClick(Sender: TObject);
    procedure miNewClick(Sender: TObject);
    procedure miCloseClick(Sender: TObject);
    procedure miHelpTopicsClick(Sender: TObject);
    procedure miAboutClick(Sender: TObject);
    procedure miFileClick(Sender: TObject);
    procedure miBuildClick(Sender: TObject);
    procedure miFontClick(Sender: TObject);
    procedure miCutClick(Sender: TObject);
    procedure miCopyClick(Sender: TObject);
    procedure miPasteClick(Sender: TObject);
    procedure miEditClick(Sender: TObject);
    procedure miSelectAllClick(Sender: TObject);
    procedure miCompileClick(Sender: TObject);
    procedure miUndoClick(Sender: TObject);
    procedure miDeleteClick(Sender: TObject);
    procedure OnReplace(Sender: TObject);
    procedure pmMainPopup(Sender: TObject);
    procedure FormResize(Sender: TObject);
    procedure FormCreate(Sender: TObject);
    procedure MakeAssoc(Assoc: Boolean);
    procedure miRunOptionsClick(Sender: TObject);
    procedure miCompileRunClick(Sender: TObject);
    procedure miGotoClick(Sender: TObject);
    procedure moCodeChange(Sender: TObject);
    procedure FormCloseQuery(Sender: TObject; var CanClose: Boolean);
    procedure moCodeStatusChange(Sender: TObject; Changes: TSynStatusChanges);
    procedure actSearchExecute(Sender: TObject);
    procedure actSearchNextExecute(Sender: TObject);
    procedure actSearchPrevExecute(Sender: TObject);
    procedure actSearchReplaceExecute(Sender: TObject);
    procedure moCodeReplaceText(Sender: TObject; const ASearch, AReplace: String; Line, Column: Integer; var Action: TSynReplaceAction);
    procedure miAssocClick(Sender: TObject);
    procedure lbFunctionsDblClick(Sender: TObject);
    function Tkn(Text: String; Num: Integer): String;
    function TknO(Text: String; Num: Integer): String;
    function GetToken(Text: String; Num: Integer; Sep: String): String;
    procedure FormDestroy(Sender: TObject);
    procedure lbFunctionsClick(Sender: TObject);
    function StrReplace(Text, OldStr, NewStr: String): String;
    procedure miShowFunctionListClick(Sender: TObject);
    procedure FormClose(Sender: TObject; var Action: TCloseAction);
    procedure scpParamsExecute(Kind: SynCompletionType; Sender: TObject; var AString: String; var x, y: Integer; var CanExecute: Boolean);
  private
    fSearchFromCaret: boolean;
    procedure DoSearchReplaceText(AReplace: boolean; ABackwards: boolean);
    procedure ShowSearchReplaceDialog(AReplace: boolean);
  end;

procedure SetStatus(Text: String);
function GetDosOutput(const CommandLine: String; WorkDir: String): String;

var
  fmMain: TfmMain;
  CurrentFile: String;
  roCopyDir: String;
  roExeFile: String;
  roParams: String;

  gbSearchBackwards: boolean;
  gbSearchCaseSensitive: boolean;
  gbSearchFromCaret: boolean;
  gbSearchSelectionOnly: boolean;
  gbSearchTextAtCaret: boolean;
  gbSearchWholeWords: boolean;
  gbSearchRegex: boolean;

  gsSearchText: string;
  gsSearchTextHistory: string;
  gsReplaceText: string;
  gsReplaceTextHistory: string;

  slNames: TStringList;
  slParams: TStringList;
  slHints: TStringList;

  Modified: Boolean = False;
  RunAfterCompile: Boolean = False;

implementation

uses
  unitOutput, unitRunOpts, dlgSearchText, dlgReplaceText, dlgConfirmReplace;

{$R *.dfm}

procedure SetStatus(Text: String);
begin
  fmMain.sbMain.Panels[0].Text := Text;
end;

procedure ShowError(Text: String);
begin
  SetStatus('Error: ' + Text);
  MessageDlg(Text, mtError, [mbOK], 0);
end;

function GetDosOutput(const CommandLine: String; WorkDir: String): String;
var
  SA: TSecurityAttributes;
  SI: TStartupInfo;
  PI: TProcessInformation;
  StdOutPipeRead, StdOutPipeWrite: THandle;
  WasOK: Boolean;
  Buffer: array[0..255] of Char;
  BytesRead: Cardinal;
  Line: String;
begin
  with SA do
  begin
    nLength := SizeOf(SA);
    bInheritHandle := True;
    lpSecurityDescriptor := nil;
  end;
  CreatePipe(StdOutPipeRead, StdOutPipeWrite, @SA, 0);
  try
    with SI do
    begin
      FillChar(SI, SizeOf(SI), 0);
      cb := SizeOf(SI);
      dwFlags := STARTF_USESHOWWINDOW or STARTF_USESTDHANDLES;
      wShowWindow := SW_HIDE;
      hStdInput := GetStdHandle(STD_INPUT_HANDLE);
      hStdOutput := StdOutPipeWrite;
      hStdError := StdOutPipeWrite;
    end;
    WasOK := CreateProcess(nil, PChar(CommandLine), nil, nil, True, 0, nil, PChar(WorkDir), SI, PI);
    CloseHandle(StdOutPipeWrite);
    if not WasOK then
      ShowError('Unable to execute compiler...')
    else
      try
        Line := '';
        repeat
          WasOK := ReadFile(StdOutPipeRead, Buffer, 255, BytesRead, nil);
          if BytesRead > 0 then
          begin
            Buffer[BytesRead] := #0;
            Line := Line + Buffer;
          end;
          Application.ProcessMessages;
        until not WasOK or (BytesRead = 0);
        WaitForSingleObject(PI.hProcess, INFINITE);
      finally
        CloseHandle(PI.hThread);
        CloseHandle(PI.hProcess);
      end;
  finally
    Result := Line;
    CloseHandle(StdOutPipeRead);
  end;
end;

procedure TfmMain.miExitClick(Sender: TObject);
begin
  if Modified then
    case MessageDlg('File modified. Save changes?', mtConfirmation, [mbYes, mbNo, mbCancel], 0) of
      mrYes: miSaveClick(Self);
      mrCancel: Exit;
    end;
  Close;
end;

procedure TfmMain.miSaveAsClick(Sender: TObject);
var
  sdSave: TSaveDialog;
begin
  if CurrentFile <> '' then
  begin
    sdSave := TSaveDialog.Create(Self);
    sdSave.Filter := 'PAWN Scripts (*.pwn)|*.pwn|All Files (*.*)|*.*';
    sdSave.FileName := ExtractFileName(CurrentFile);
    sdSave.DefaultExt := 'pwn';
    if sdSave.Execute then
    begin
      if FileExists(sdSave.FileName) then
        if MessageDlg('File exists. Overwrite?', mtConfirmation, [mbYes, mbNo], 0) = mrNo then
        begin
          sdSave.Free;
          Exit;
        end;
      CurrentFile := sdSave.FileName;
      moCode.Lines.SaveToFile(CurrentFile);
      Modified := False;
      tbSave.Enabled := Modified;
      Caption := ExtractFileName(CurrentFile) + ' - Pawno';
      SetStatus('File saved as ''' + ExtractFileName(CurrentFile) + '''.');
    end;
    sdSave.Free;
  end;
end;

procedure TfmMain.miSaveClick(Sender: TObject);
begin
  if CurrentFile <> '' then
    if CurrentFile = 'Untitled' then
      miSaveAsClick(Self)
    else
    begin
      moCode.Lines.SaveToFile(CurrentFile);
      Modified := False;
      tbSave.Enabled := Modified;
      SetStatus('File ''' + ExtractFileName(CurrentFile) + ''' saved.');
    end;
end;

procedure TfmMain.miOpenClick(Sender: TObject);
var
  odOpen: TOpenDialog;
begin
  if Modified then
    case MessageDlg('File modified. Save changes?', mtConfirmation, [mbYes, mbNo, mbCancel], 0) of
      mrYes: miSaveClick(Self);
      mrCancel: Exit;
    end;
  odOpen := TOpenDialog.Create(Self);
  odOpen.Filter := 'PAWN Scripts (*.pwn)|*.pwn|All Files (*.*)|*.*';
  odOpen.FileName := ExtractFileName(CurrentFile);
  if odOpen.Execute then
  begin
    CurrentFile := odOpen.FileName;
    Caption := ExtractFileName(CurrentFile) + ' - Pawno';
    moCode.Lines.LoadFromFile(CurrentFile);
    moCode.Enabled := True;
    moCode.Gutter.ShowLineNumbers := True;
    lbFunctions.Enabled := True;
    Modified := False;
    tbSave.Enabled := Modified;
    tbFind.Enabled := True;
    tbFindNext.Enabled := True;
    tbFindPrev.Enabled := True;
    tbReplace.Enabled := True;
    tbCompile.Enabled := True;
    tbCompileRun.Enabled := True;
  end;
  odOpen.Free;
  SetStatus('File ''' + ExtractFileName(CurrentFile) + ''' opened.');
end;

procedure TfmMain.miNewClick(Sender: TObject);
begin
  if Modified then
    case MessageDlg('File modified. Save changes?', mtConfirmation, [mbYes, mbNo, mbCancel], 0) of
      mrYes: miSaveClick(Self);
      mrCancel: Exit;
    end;
  CurrentFile := 'Untitled';
  Caption := CurrentFile + ' - Pawno';
  moCode.Lines.Clear;
  if FileExists(ExtractFilePath(ParamStr(0)) + 'new.pwn') then
    moCode.Lines.LoadFromFile(ExtractFilePath(ParamStr(0)) + 'new.pwn');
  moCode.Enabled := True;
  moCode.Gutter.ShowLineNumbers := True;
  lbFunctions.Enabled := True;
  Modified := False;
  tbSave.Enabled := Modified;
  SetStatus('New file created.');
  tbFind.Enabled := True;
  tbFindNext.Enabled := True;
  tbFindPrev.Enabled := True;
  tbReplace.Enabled := True;
  tbCompile.Enabled := True;
  tbCompileRun.Enabled := True;
end;

procedure TfmMain.miCloseClick(Sender: TObject);
begin
  if Modified then
    case MessageDlg('File modified. Save changes?', mtConfirmation, [mbYes, mbNo, mbCancel], 0) of
      mrYes: miSaveClick(Self);
      mrCancel: Exit;
    end;
  if CurrentFile = 'Untitled' then
    SetStatus('Pawno is ready.')
  else
    SetStatus('File ''' + ExtractFileName(CurrentFile) + ''' closed.');
  CurrentFile := '';
  Caption := 'Pawno';
  moCode.Lines.Clear;
  Modified := False;
  tbSave.Enabled := Modified;
  moCode.Enabled := False;
  moCode.Gutter.ShowLineNumbers := False;
  lbFunctions.Enabled := False;
  sbMain.Panels[1].Text := '';
  tbFind.Enabled := False;
  tbFindNext.Enabled := False;
  tbFindPrev.Enabled := False;
  tbReplace.Enabled := False;
  tbCompile.Enabled := False;
  tbCompileRun.Enabled := False;
end;

procedure TfmMain.miHelpTopicsClick(Sender: TObject);
begin
  ShellExecute(0, 'open', 'pawn-lang.pdf', nil, PChar(ExtractFilePath(ParamStr(0))), SW_SHOWNORMAL);
end;

procedure TfmMain.miAboutClick(Sender: TObject);
begin
  MessageDlg('Pawno - The PAWN Compiler GUI'#13#10 +
             'Version 1.0'#13#10#13#10 +
             'This program uses the amazing SynEdit!'#13#10 +
             'http://synedit.sourceforge.net/'#13#10#13#10 +
             'Coded by spookie for SA:MP - www.sa-mp.com', mtInformation, [mbOK], 0);
end;

procedure TfmMain.miFileClick(Sender: TObject);
begin
  miClose.Enabled := CurrentFile <> '';
  miSave.Enabled := CurrentFile <> '';
  miSaveAs.Enabled := CurrentFile <> '';
end;

procedure TfmMain.miBuildClick(Sender: TObject);
begin
  miCompile.Enabled := CurrentFile <> '';
  miCompileRun.Enabled := CurrentFile <> '';
end;

procedure TfmMain.miFontClick(Sender: TObject);
var
  fdFont: TFontDialog;
  Ini: TIniFile;
begin
  fdFont := TFontDialog.Create(Self);
  fdFont.Font := moCode.Font;
  fdFont.Options := [];
  if fdFont.Execute then
  begin
    moCode.Font := fdFont.Font;
    lbFunctions.Font.Name := moCode.Font.Name;
    lbFunctions.Font.Size := moCode.Font.Size;
  end;
  fdFont.Free;
  Ini := TIniFile.Create(ExtractFilePath(ParamStr(0)) + 'settings.ini');
  Ini.WriteString('Display', 'Font_Name', moCode.Font.Name);
  Ini.WriteInteger('Display', 'Font_Size', moCode.Font.Size);
  Ini.UpdateFile;
  Ini.Free;
end;

procedure TfmMain.miCutClick(Sender: TObject);
begin
  moCode.CutToClipboard;
end;

procedure TfmMain.miCopyClick(Sender: TObject);
begin
  moCode.CopyToClipboard;
end;

procedure TfmMain.miPasteClick(Sender: TObject);
begin
  moCode.PasteFromClipboard;
end;

procedure TfmMain.miEditClick(Sender: TObject);
begin
  miUndo.Enabled := CurrentFile <> '';
  miCut.Enabled := CurrentFile <> '';
  miCopy.Enabled := CurrentFile <> '';
  miPaste.Enabled := CurrentFile <> '';
  miDelete.Enabled := CurrentFile <> '';
  miFind.Enabled := CurrentFile <> '';
  miFindNext.Enabled := CurrentFile <> '';
  miFindPrev.Enabled := CurrentFile <> '';
  miReplace.Enabled := CurrentFile <> '';
  miGoto.Enabled := CurrentFile <> '';
  miSelectAll.Enabled := CurrentFile <> '';
end;

procedure TfmMain.miSelectAllClick(Sender: TObject);
begin
  moCode.SelectAll;
end;

procedure TfmMain.miCompileClick(Sender: TObject);
var
  fmOut: TfmOutput;
begin
  if CurrentFile <> '' then
  begin
    if CurrentFile = 'Untitled' then miSaveAsClick(Self);
    if CurrentFile = 'Untitled' then Exit;
    if Modified then miSaveClick(Self);
    fmOut := TfmOutput.Create(Self);
    fmOut.ShowModal;
    fmOut.Free;
  end;
end;

procedure TfmMain.miUndoClick(Sender: TObject);
begin
  moCode.Undo;
end;

procedure TfmMain.miDeleteClick(Sender: TObject);
begin
  moCode.ClearSelection;
end;

procedure TfmMain.OnReplace(Sender: TObject);
begin
  with Sender as TReplaceDialog do
    while True do
    begin
      if moCode.SelText <> FindText then OnFind(Sender);
      if moCode.SelLength = 0 then Break;
      moCode.SelText := ReplaceText;
      if not (frReplaceAll in Options) then Break;
      Application.ProcessMessages;
      if Application.Terminated then Break;
    end;
  moCode.Refresh;
end;

procedure TfmMain.pmMainPopup(Sender: TObject);
begin
  piUndo.Enabled := CurrentFile <> '';
  piCut.Enabled := CurrentFile <> '';
  piCopy.Enabled := CurrentFile <> '';
  piPaste.Enabled := CurrentFile <> '';
  piDelete.Enabled := CurrentFile <> '';
  piSelectAll.Enabled := CurrentFile <> '';
end;

procedure TfmMain.FormResize(Sender: TObject);
begin
  sbMain.Panels[0].Width := ClientWidth - 120;
end;

procedure TfmMain.FormCreate(Sender: TObject);
var
  Ini: TIniFile;
  slFile: TStringList;
  i: Integer;
  hFind: THandle;
  First: Boolean;
  p: Integer;
  Line, Func, Name, Params, Hint, Param: String;
  FindData: TWin32FindData;
begin
  slNames := TStringList.Create;
  slParams := TStringList.Create;
  moCode.Font.Style := [];
  Ini := TIniFile.Create(ExtractFilePath(ParamStr(0)) + 'settings.ini');
  roCopyDir := Ini.ReadString('RunOpts', 'CopyDir', '');
  roExeFile := Ini.ReadString('RunOpts', 'ExeFile', '');
  roParams := Ini.ReadString('RunOpts', 'Params', '');
  moCode.Font.Name := Ini.ReadString('Display', 'Font_Name', 'Courier New');
  moCode.Font.Size := Ini.ReadInteger('Display', 'Font_Size', 10);
  lbFunctions.Font.Name := moCode.Font.Name;
  lbFunctions.Font.Size := moCode.Font.Size;
  miAssoc.Checked := Ini.ReadBool('General', 'FileAssoc', True);
  miShowFunctionList.Checked := Ini.ReadBool('Display', 'ShowFuncList', True);
  spLitter.Visible := miShowFunctionList.Checked;
  lbFunctions.Visible := miShowFunctionList.Checked;
  Left := Ini.ReadInteger('Display', 'WindowX', Left);
  Top := Ini.ReadInteger('Display', 'WindowY', Top);
  ClientWidth := Ini.ReadInteger('Display', 'WindowW', ClientWidth);
  ClientHeight := Ini.ReadInteger('Display', 'WindowH', ClientHeight);
  lbFunctions.Width := Ini.ReadInteger('Display', 'Splitter', lbFunctions.Width);
  if Ini.ReadBool('Display', 'WindowMax', False) then WindowState := wsMaximized;
  Ini.Free;
  MakeAssoc(miAssoc.Checked);
  SetStatus('Pawno is ready.');
  First := True;
  slHints := TStringList.Create;
  slFile := TStringList.Create;
  hFind := FindFirstFile(PChar(ExtractFilePath(ParamStr(0)) + 'include\*.inc'), FindData);
  repeat
    slFile.LoadFromFile(ExtractFilePath(ParamStr(0)) + 'include\' + FindData.cFileName);
    if First then
      First := False
    else
    begin
      lbFunctions.Items.Add(' ');
      slHints.Add('');
    end;
    lbFunctions.Items.Add(' ');
    slHints.Add('');
    lbFunctions.Items.Add(' // ' + FindData.cFileName);
    slHints.Add('Functions from file: ' + FindData.cFileName);
    lbFunctions.Items.Add(' ');
    slHints.Add('');
    for i := 0 to slFile.Count - 1 do
    begin
      Line := Trim(slFile[i]);
      if Tkn(Line, 1) = 'native' then
      begin
        p := Pos('native', Line) + 7;
        Name := Copy(Line, p, Pos('(', Line) - p);
        if LowerCase(Copy(Name, 1, 6)) = 'float:' then Name := Copy(Name, 8, Length(Name));
        if LowerCase(Copy(Name, 1, 5)) = 'file:' then Name := Copy(Name, 7, Length(Name));
        if LowerCase(Copy(Name, 1, 5)) = 'bool:' then Name := Copy(Name, 7, Length(Name));
        scpCode.InsertList.Add(Name);
        p := Pos('(', Line) + 1;
        Params := Copy(Line, p, Pos(')', Line) - p);
        scpCode.ItemList.Add('native \column{}\style{+B}' + Name + '\style{-B}(' + Params + ')');
        slNames.Add(Name);
        if Params = '' then
          Hint := '"/* No parameters expected */"'
        else
        begin
          Hint := '';
          p := 1;
          repeat
            Param := GetToken(Params, p, ',');
            if Param <> '' then
            begin
              if Hint = '' then
                Hint := '"' + Param + ',"'
              else
                Hint := Hint + ',"' + Param + ',"';
              Inc(p);
            end;
          until Param = '';
        end;
        if Hint[Length(Hint) - 1] = ',' then
        begin
          Hint[Length(Hint) - 1] := '"';
          SetLength(Hint, Length(Hint) - 1);
        end;
        slParams.Add(Hint);
        if (LowerCase(Tkn(Line, 2)) = 'float:') or (LowerCase(Tkn(Line, 2)) = 'file:') or (LowerCase(Tkn(Line, 2)) = 'bool:') then
          Func := Copy(Tkn(Line, 3), 1, Pos('(', Tkn(Line, 3)) - 1)
        else
          Func := Copy(Tkn(Line, 2), 1, Pos('(', Tkn(Line, 2)) - 1);
        if Pos(':', Func) <> 0 then Func := Copy(Func, Pos(':', Func) + 1, Length(Func));
        if Pos('operator', Func) = 0 then
        begin
          lbFunctions.Items.Add(Func);
          slHints.Add('[' + String(FindData.cFileName) + ']  ' + Line);
        end;
      end;
    end;
  until not FindNextFile(hFind, FindData);
  slFile.Free;
  if FileExists(ParamStr(1)) then
  begin
    CurrentFile := ParamStr(1);
    Caption := ExtractFileName(CurrentFile) + ' - Pawno';
    moCode.Lines.LoadFromFile(CurrentFile);
    moCode.Enabled := True;
    moCode.Gutter.ShowLineNumbers := True;
    lbFunctions.Enabled := True;
    Modified := False;
    tbSave.Enabled := Modified;
    tbFind.Enabled := True;
    tbFindNext.Enabled := True;
    tbFindPrev.Enabled := True;
    tbReplace.Enabled := True;
    tbCompile.Enabled := True;
    tbCompileRun.Enabled := True;
  end;
end;

procedure TfmMain.MakeAssoc(Assoc: Boolean);
var
  Ini: TIniFile;
  Reg: TRegistry;
begin
  Ini := TIniFile.Create(ExtractFilePath(ParamStr(0)) + 'settings.ini');
  Ini.WriteBool('General', 'FileAssoc', Assoc);
  Ini.UpdateFile;
  Ini.Free;
  Reg := TRegistry.Create;
  Reg.RootKey := HKEY_CLASSES_ROOT;
  if Assoc then
  begin
    Reg.OpenKey('PAWN.Script\DefaultIcon', True);
    Reg.WriteString('', Application.ExeName + ',1');
    Reg.CloseKey;
    Reg.OpenKey('PAWN.Script\shell', True);
    Reg.WriteString('', 'Open');
    Reg.CloseKey;
    Reg.OpenKey('PAWN.Script\shell\Open\command', True);
    Reg.WriteString('', Application.ExeName + ' "%1"');
    Reg.CloseKey;
    Reg.OpenKey('.pwn', True);
    Reg.WriteString('', 'PAWN.Script');
    Reg.CloseKey;
  end
  else
  begin
    Reg.OpenKey('PAWN.Script\DefaultIcon', True);
    if Reg.ReadString('') = Application.ExeName + ',1' then
    begin
      Reg.DeleteKey('PAWN.Script');
      Reg.DeleteKey('.pwn');
    end;
  end;
  Reg.Free;
end;

procedure TfmMain.miRunOptionsClick(Sender: TObject);
var
  fmRun: TfmRunOptions;
begin
  fmRun := TfmRunOptions.Create(Self);
  fmRun.ShowModal;
  fmRun.Free;
end;

procedure TfmMain.miCompileRunClick(Sender: TObject);
begin
  if roExeFile = '' then miRunOptionsClick(Self);
  if roExeFile <> '' then
  begin
    RunAfterCompile := True;
    miCompileClick(Self);
  end;
end;

procedure TfmMain.miGotoClick(Sender: TObject);
var
  s: String;
begin
  s := '0';
  if InputQuery('Go to...', 'Enter line number:', s) then
  begin
    moCode.CaretX := 0;
    moCode.CaretY := StrToIntDef(s, 0);
  end;
end;

procedure TfmMain.moCodeChange(Sender: TObject);
begin
  Modified := True;
  tbSave.Enabled := Modified;
end;

procedure TfmMain.FormCloseQuery(Sender: TObject; var CanClose: Boolean);
begin
  CanClose := False;
  if Modified then
    case MessageDlg('File modified. Save changes?', mtConfirmation, [mbYes, mbNo, mbCancel], 0) of
      mrYes: miSaveClick(Self);
      mrCancel: Exit;
    end;
  CanClose := True;
end;

procedure TfmMain.moCodeStatusChange(Sender: TObject; Changes: TSynStatusChanges);
begin
  sbMain.Panels[1].Text := 'Ln: ' + IntToStr(moCode.CaretY) + '   Col: ' + IntToStr(moCode.CaretX);
end;

procedure TfmMain.DoSearchReplaceText(AReplace: boolean; ABackwards: boolean);
var
  Options: TSynSearchOptions;
begin
  SetStatus('');
  if AReplace then
    Options := [ssoPrompt, ssoReplace, ssoReplaceAll]
  else
    Options := [];
  if ABackwards then
    Include(Options, ssoBackwards);
  if gbSearchCaseSensitive then
    Include(Options, ssoMatchCase);
  if not fSearchFromCaret then
    Include(Options, ssoEntireScope);
  if gbSearchSelectionOnly then
    Include(Options, ssoSelectedOnly);
  if gbSearchWholeWords then
    Include(Options, ssoWholeWord);
  if gbSearchRegex then
    moCode.SearchEngine := SynEditRegexSearch
  else
    moCode.SearchEngine := SynEditSearch;
  if moCode.SearchReplace(gsSearchText, gsReplaceText, Options) = 0 then
  begin
    MessageBeep(MB_ICONASTERISK);
    SetStatus('Text not found.');
    if ssoBackwards in Options then
      moCode.BlockEnd := moCode.BlockBegin
    else
      moCode.BlockBegin := moCode.BlockEnd;
    moCode.CaretXY := moCode.BlockBegin;
  end;

  if ConfirmReplaceDialog <> nil then
    ConfirmReplaceDialog.Free;
end;

procedure TfmMain.ShowSearchReplaceDialog(AReplace: boolean);
var
  dlg: TTextSearchDialog;
begin
  SetStatus('');
  if AReplace then
    dlg := TTextReplaceDialog.Create(Self)
  else
    dlg := TTextSearchDialog.Create(Self);
  with dlg do try
    // assign search options
    SearchBackwards := gbSearchBackwards;
    SearchCaseSensitive := gbSearchCaseSensitive;
    SearchFromCursor := gbSearchFromCaret;
    SearchInSelectionOnly := gbSearchSelectionOnly;
    // start with last search text
    SearchText := gsSearchText;
    if gbSearchTextAtCaret then begin
      // if something is selected search for that text
      if moCode.SelAvail and (moCode.BlockBegin.Line = moCode.BlockEnd.Line)
      then
        SearchText := moCode.SelText
      else
        SearchText := moCode.GetWordAtRowCol(moCode.CaretXY);
    end;
    SearchTextHistory := gsSearchTextHistory;
    if AReplace then with dlg as TTextReplaceDialog do begin
      ReplaceText := gsReplaceText;
      ReplaceTextHistory := gsReplaceTextHistory;
    end;
    SearchWholeWords := gbSearchWholeWords;
    if ShowModal = mrOK then begin
      gbSearchBackwards := SearchBackwards;
      gbSearchCaseSensitive := SearchCaseSensitive;
      gbSearchFromCaret := SearchFromCursor;
      gbSearchSelectionOnly := SearchInSelectionOnly;
      gbSearchWholeWords := SearchWholeWords;
      gbSearchRegex := SearchRegularExpression;
      gsSearchText := SearchText;
      gsSearchTextHistory := SearchTextHistory;
      if AReplace then with dlg as TTextReplaceDialog do begin
        gsReplaceText := ReplaceText;
        gsReplaceTextHistory := ReplaceTextHistory;
      end;
      fSearchFromCaret := gbSearchFromCaret;
      if gsSearchText <> '' then begin
        DoSearchReplaceText(AReplace, gbSearchBackwards);
        fSearchFromCaret := TRUE;
      end;
    end;
  finally
    dlg.Free;
  end;
end;

procedure TfmMain.actSearchExecute(Sender: TObject);
begin
  ShowSearchReplaceDialog(FALSE);
end;

procedure TfmMain.actSearchNextExecute(Sender: TObject);
begin
  DoSearchReplaceText(FALSE, FALSE);
end;

procedure TfmMain.actSearchPrevExecute(Sender: TObject);
begin
  DoSearchReplaceText(FALSE, TRUE);
end;

procedure TfmMain.actSearchReplaceExecute(Sender: TObject);
begin
  ShowSearchReplaceDialog(TRUE);
end;

procedure TfmMain.moCodeReplaceText(Sender: TObject; const ASearch,
  AReplace: String; Line, Column: Integer; var Action: TSynReplaceAction);
var
  APos: TPoint;
  EditRect: TRect;
begin
  if ASearch = AReplace then
    Action := raSkip
  else begin
    APos := moCode.ClientToScreen(
      moCode.RowColumnToPixels(
      moCode.BufferToDisplayPos(
        MakeBufferCoord(Column, Line) ) ) );
    EditRect := ClientRect;
    EditRect.TopLeft := ClientToScreen(EditRect.TopLeft);
    EditRect.BottomRight := ClientToScreen(EditRect.BottomRight);

    if ConfirmReplaceDialog = nil then
      ConfirmReplaceDialog := TConfirmReplaceDialog.Create(Application);
    ConfirmReplaceDialog.PrepareShow(EditRect, APos.X, APos.Y,
      APos.Y + moCode.LineHeight, ASearch);
    case ConfirmReplaceDialog.ShowModal of
      mrYes: Action := raReplace;
      mrYesToAll: Action := raReplaceAll;
      mrNo: Action := raSkip;
      else Action := raCancel;
    end;
  end;
end;

procedure TfmMain.miAssocClick(Sender: TObject);
begin
  miAssoc.Checked := not miAssoc.Checked;
  MakeAssoc(miAssoc.Checked);
end;

procedure TfmMain.lbFunctionsDblClick(Sender: TObject);
var
  s: String;
begin
  if moCode.Enabled then
    if lbFunctions.Items[lbFunctions.ItemIndex][1] <> ' ' then
    begin
      s := moCode.Lines[moCode.CaretY - 1];
      s := Copy(s, 1, moCode.CaretX - 1) + lbFunctions.Items[lbFunctions.ItemIndex] + '()' + Copy(s, moCode.CaretX, Length(s));
      moCode.SetFocus;
      moCode.Lines[moCode.CaretY - 1] := s;
      moCode.CaretX := moCode.CaretX + Length(lbFunctions.Items[lbFunctions.ItemIndex]) + 1;
    end;
end;

function TfmMain.Tkn(Text: String; Num: Integer): String;
begin
  Result := GetToken(Text, Num, ' ');
end;

function TfmMain.GetToken(Text: String; Num: Integer; Sep: String): String;
var
  i, n, TextLen, SepLen: Integer;
  s: String;
begin
  n := 0;
  i := 0;
  s := '';
  TextLen := Length(Text);
  SepLen := Length(Sep);
  if TextLen > 0 then
    while i <= TextLen do
    begin
      if n = Num - 1 then
      begin
        if Copy(Text, i + 1, SepLen) = Sep then Break;
        s := s + Copy(Text, i + 1, 1);
      end;
      if Copy(Text, i + 1, SepLen) = Sep then
      begin
        Inc(n);
        Inc(i, SepLen - 1);
      end;
      Inc(i);
    end;
  Result := s;
end;

function TfmMain.TknO(Text: String; Num: Integer): String;
var
  i, TextLen, SepLen, n: Integer;
  s, Sep: String;
begin
  Sep := ' ';
  n := 0;
  i := 0;
  s := '';
  TextLen := Length(Text);
  SepLen := Length(Sep);
  if TextLen > 0 then
    while i <= TextLen do
    begin
      if n >= Num - 1 then s := s + Copy(Text, i + 1, 1);
      if Copy(Text, i + 1, SepLen) = Sep then
      begin
        Inc(n);
        Inc(i, SepLen - 1);
      end;
      Inc(i);
    end;
  Result := s;
end;

procedure TfmMain.FormDestroy(Sender: TObject);
begin
  slHints.Free;
  slParams.Free;
end;

procedure TfmMain.lbFunctionsClick(Sender: TObject);
begin
  SetStatus(slHints[lbFunctions.ItemIndex]);
end;

function TfmMain.StrReplace(Text, OldStr, NewStr: String): String;
begin
  if Copy(Text, Pos(OldStr, Text), Length(OldStr)) = OldStr then
    repeat
      Insert(NewStr, Text, Pos(OldStr, Text));
      Delete(Text, Pos(OldStr, Text), Length(OldStr));
    until Copy(Text, Pos(OldStr, Text), Length(OldStr)) <> OldStr;
  Result := Text;
end;

procedure TfmMain.miShowFunctionListClick(Sender: TObject);
var
  Ini: TIniFile;
begin
  miShowFunctionList.Checked := not miShowFunctionList.Checked;
  lbFunctions.Visible := miShowFunctionList.Checked;
  spLitter.Visible := miShowFunctionList.Checked;
  Ini := TIniFile.Create(ExtractFilePath(ParamStr(0)) + 'settings.ini');
  Ini.WriteBool('Display', 'ShowFuncList', miShowFunctionList.Checked);
  Ini.UpdateFile;
  Ini.Free;
end;

procedure TfmMain.FormClose(Sender: TObject; var Action: TCloseAction);
var
  Ini: TIniFile;
begin
  Ini := TIniFile.Create(ExtractFilePath(ParamStr(0)) + 'settings.ini');
  Ini.WriteBool('Display', 'WindowMax', WindowState = wsMaximized);
  WindowState := wsNormal;
  Application.ProcessMessages;
  Ini.WriteInteger('Display', 'WindowX', Left);
  Ini.WriteInteger('Display', 'WindowY', Top);
  Ini.WriteInteger('Display', 'WindowW', ClientWidth);
  Ini.WriteInteger('Display', 'WindowH', ClientHeight);
  Ini.WriteInteger('Display', 'Splitter', lbFunctions.Width);
  Ini.UpdateFile;
  Ini.Free;
end;

procedure TfmMain.scpParamsExecute(Kind: SynCompletionType; Sender: TObject;
  var AString: String; var x, y: Integer; var CanExecute: Boolean);
var locline, lookup: String;
    TmpX, savepos, StartX,
    ParenCounter,
    TmpLocation,
    FuncIndex      : Integer;
    FoundMatch     : Boolean;
begin
  //Param Completion is different than Code Completion.  We can't just use
  //the string passed to us we have to figure out what they are looking for,
  //which is language dependant For this demo, I assume that it has to be on the
  //*same* line, then do some paren checking.  For the sake of the demo, the
  //function will be the word directly before the paren.  In other languages you
  //would want to do something like grab everything before the last end of
  //statement char (like in ObjectPascal it's the ';' char).  It *does* support
  //embedded functions (Hense the paren checking).  In this case, commas are the
  //delimiter so they are incremented accordingly.

  //Also everything is hard coded in.  You will want to have some kind of
  //structure that you are using instead of hard coding the parameters in

  FuncIndex := -1;
  with TSynCompletionProposal(Sender).Editor do
  begin
    locLine := LineText;

    //go back from the cursor and find the first open paren
    TmpX := CaretX;
    if TmpX > length(locLine) then
      TmpX := length(locLine)
    else dec(TmpX);
    FoundMatch := False;
    TmpLocation := 0;
    while (TmpX > 0) and not(FoundMatch) do
    begin
      if LocLine[TmpX] = ',' then
      begin
        inc(TmpLocation);
        dec(TmpX);
      end else if LocLine[TmpX] = ')' then
      begin
        //We found a close, go till it's opening paren
        ParenCounter := 1;
        dec(TmpX);
        while (TmpX > 0) and (ParenCounter > 0) do
        begin
          if LocLine[TmpX] = ')' then inc(ParenCounter)
          else if LocLine[TmpX] = '(' then dec(ParenCounter);
          dec(TmpX);
        end;
        if TmpX > 0 then dec(TmpX);  //eat the open paren
      end else if locLine[TmpX] = '(' then
      begin
        //we have a valid open paren, lets see what the word before it is
        StartX := TmpX;
        while (TmpX > 0) and not(locLine[TmpX] in TSynValidStringChars) do
          Dec(TmpX);
        if TmpX > 0 then
        begin
          SavePos := TmpX;
          While (TmpX > 0) and (locLine[TmpX] in TSynValidStringChars) do
            dec(TmpX);
          inc(TmpX);
          lookup := Uppercase(Copy(LocLine, TmpX, SavePos - TmpX + 1));
          FuncIndex := slNames.IndexOf(Lookup);
          FoundMatch := FuncIndex > -1;
          if not(FoundMatch) then
          begin
            TmpX := StartX;
            dec(TmpX);
          end;
        end;
      end else dec(TmpX)
    end;
  end;

  CanExecute := FoundMatch;

  if CanExecute then
  begin
    TSynCompletionProposal(Sender).Form.CurrentIndex := TmpLocation;
    if Lookup <> TSynCompletionProposal(Sender).PreviousToken then
    begin
      TSynCompletionProposal(Sender).ItemList.Clear;
      TSynCompletionProposal(Sender).ItemList.Add(slParams[FuncIndex]);
    end;
  end else TSynCompletionProposal(Sender).ItemList.Clear;
end;

end.
