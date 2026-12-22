unit unitOutput;

interface

uses
  Windows, Messages, SysUtils, Variants, Classes, Graphics, Controls, Forms, Dialogs, StdCtrls,
  ShellAPI;

type
  TfmOutput = class(TForm)
    moOutput: TMemo;
    procedure FormActivate(Sender: TObject);
    procedure FormKeyDown(Sender: TObject; var Key: Word; Shift: TShiftState);
  end;

var
  fmOutput: TfmOutput;

implementation

uses Main;

{$R *.dfm}

procedure TfmOutput.FormActivate(Sender: TObject);
var
  AmxFile: String;
begin
  AmxFile := ChangeFileExt(CurrentFile, '.amx');
  SetStatus('Compiling ''' + ExtractFileName(CurrentFile) + '''...');
  moOutput.Text := GetDosOutput(ExtractFilePath(ParamStr(0)) + 'pawncc -;+ -(+ "' + CurrentFile + '"', ExtractFilePath(CurrentFile));
  if FileExists(AmxFile) then
  begin
    SetStatus('File ''' + ExtractFileName(CurrentFile) + ''' has been compiled to ''' + ExtractFileName(AmxFile) + '''.');
    if RunAfterCompile then
    begin
      CopyFile(PChar(AmxFile), PChar(roCopyDir + ExtractFileName(AmxFile)), False);
      ShellExecute(0, 'open', PChar(roExeFile), PChar(roParams), PChar(ExtractFilePath(roExeFile)), SW_SHOWNORMAL);
    end;
  end
  else
    SetStatus('Unable to compile ''' + ExtractFileName(CurrentFile) + '''.');
  RunAfterCompile := False;
end;

procedure TfmOutput.FormKeyDown(Sender: TObject; var Key: Word; Shift: TShiftState);
begin
  if Key = VK_ESCAPE then Close;
end;

end.
