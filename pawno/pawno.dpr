program pawno;

uses
  Forms,
  Main in 'Main.pas' {fmMain},
  unitOutput in 'unitOutput.pas' {fmOutput},
  unitRunOpts in 'unitRunOpts.pas' {fmRunOptions},
  dlgConfirmReplace in 'dlgConfirmReplace.pas' {ConfirmReplaceDialog},
  dlgReplaceText in 'dlgReplaceText.pas' {TextReplaceDialog},
  dlgSearchText in 'dlgSearchText.pas' {TextSearchDialog};

{$R *.res}

{$DESCRIPTION 'Pawno - The PAWN Compiler GUI - Coded by spookie for SA:MP - www.sa-mp.com'}

begin
  Application.Initialize;
  Application.Title := 'Pawno';
  Application.CreateForm(TfmMain, fmMain);
  Application.CreateForm(TConfirmReplaceDialog, ConfirmReplaceDialog);
  Application.Run;
end.
