unit unitRunOpts;

interface

uses
  Windows, Messages, SysUtils, Variants, Classes, Graphics, Controls, Forms, Dialogs, StdCtrls,
  IniFiles;

type
  TfmRunOptions = class(TForm)
    lblCopyDir: TLabel;
    edCopyDir: TEdit;
    lblExeFile: TLabel;
    edExeFile: TEdit;
    bnSave: TButton;
    bnCancel: TButton;
    lblParams: TLabel;
    edParams: TEdit;
    procedure bnCancelClick(Sender: TObject);
    procedure bnSaveClick(Sender: TObject);
    procedure FormCreate(Sender: TObject);
  end;

var
  fmRunOptions: TfmRunOptions;

implementation

uses Main;

{$R *.dfm}

procedure TfmRunOptions.bnCancelClick(Sender: TObject);
begin
  Close;
end;

procedure TfmRunOptions.bnSaveClick(Sender: TObject);
var
  Ini: TIniFile;
begin
  if Copy(edCopyDir.Text, Length(edCopyDir.Text), 1) <> '\' then edCopyDir.Text := edCopyDir.Text + '\';
  roCopyDir := edCopyDir.Text;
  roExeFile := edExeFile.Text;
  roParams := edParams.Text;
  Ini := TIniFile.Create(ExtractFilePath(ParamStr(0)) + 'settings.ini');
  Ini.WriteString('RunOpts', 'CopyDir', edCopyDir.Text);
  Ini.WriteString('RunOpts', 'ExeFile', edExeFile.Text);
  Ini.WriteString('RunOpts', 'Params', edParams.Text);
  Ini.UpdateFile;
  Ini.Free;
  Close;
end;

procedure TfmRunOptions.FormCreate(Sender: TObject);
begin
  edCopyDir.Text := roCopyDir;
  edExeFile.Text := roExeFile;
  edParams.Text := roParams;
end;

end.
