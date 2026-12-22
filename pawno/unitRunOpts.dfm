object fmRunOptions: TfmRunOptions
  Left = 191
  Top = 107
  BorderStyle = bsDialog
  Caption = 'Run Options'
  ClientHeight = 202
  ClientWidth = 376
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -11
  Font.Name = 'MS Sans Serif'
  Font.Style = []
  OldCreateOrder = False
  OnCreate = FormCreate
  PixelsPerInch = 96
  TextHeight = 13
  object lblCopyDir: TLabel
    Left = 16
    Top = 16
    Width = 110
    Height = 13
    Caption = 'Copy script to directory:'
  end
  object lblExeFile: TLabel
    Left = 16
    Top = 64
    Width = 77
    Height = 13
    Caption = 'Execute this file:'
  end
  object lblParams: TLabel
    Left = 16
    Top = 112
    Width = 109
    Height = 13
    Caption = 'With these parameters:'
  end
  object edCopyDir: TEdit
    Left = 16
    Top = 32
    Width = 337
    Height = 21
    TabOrder = 0
  end
  object edExeFile: TEdit
    Left = 16
    Top = 80
    Width = 337
    Height = 21
    TabOrder = 1
  end
  object bnSave: TButton
    Left = 200
    Top = 160
    Width = 75
    Height = 25
    Caption = 'Save'
    TabOrder = 2
    OnClick = bnSaveClick
  end
  object bnCancel: TButton
    Left = 280
    Top = 160
    Width = 75
    Height = 25
    Caption = 'Cancel'
    TabOrder = 3
    OnClick = bnCancelClick
  end
  object edParams: TEdit
    Left = 16
    Top = 128
    Width = 337
    Height = 21
    TabOrder = 4
  end
end
