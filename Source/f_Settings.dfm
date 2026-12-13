object fmSettings: TfmSettings
  Left = 0
  Top = 0
  BorderStyle = bsDialog
  Caption = 'Settings'
  ClientHeight = 316
  ClientWidth = 440
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -12
  Font.Name = 'Segoe UI'
  Font.Style = []
  Position = poOwnerFormCenter
  OnCloseQuery = FormCloseQuery
  TextHeight = 15
  object gbBetfair: TGroupBox
    Left = 8
    Top = 8
    Width = 424
    Height = 263
    Caption = ' Betfair '
    TabOrder = 0
    object lbAppKey: TLabel
      Left = 12
      Top = 28
      Width = 46
      Height = 15
      Caption = 'App Key:'
      FocusControl = edAppKey
    end
    object lbUsername: TLabel
      Left = 12
      Top = 60
      Width = 56
      Height = 15
      Caption = 'Username:'
      FocusControl = edUsername
    end
    object lbPassword: TLabel
      Left = 12
      Top = 146
      Width = 53
      Height = 15
      Caption = 'Password:'
      FocusControl = edPassword
    end
    object lbKeepAlive: TLabel
      Left = 12
      Top = 178
      Width = 58
      Height = 15
      Caption = 'Keep alive:'
      FocusControl = edKeepAlive
    end
    object lbKeepAliveUnit: TLabel
      Left = 192
      Top = 178
      Width = 88
      Height = 15
      Caption = 'minutes (5 - 600)'
    end
    object lbNote: TLabel
      Left = 12
      Top = 210
      Width = 400
      Height = 45
      AutoSize = False
      Caption = 
        'The App Key and the password are stored encrypted for the curren' +
        't Windows user. Without "Remember password" the password is kept' +
        ' only until the program is closed (if empty, it is asked on Conn' +
        'ect).'
      WordWrap = True
    end
    object edAppKey: TEdit
      Left = 110
      Top = 25
      Width = 300
      Height = 23
      PasswordChar = '*'
      TabOrder = 0
    end
    object edUsername: TEdit
      Left = 110
      Top = 57
      Width = 300
      Height = 23
      PasswordChar = '*'
      TabOrder = 1
    end
    object cbShowCredentials: TCheckBox
      Left = 110
      Top = 88
      Width = 300
      Height = 17
      Caption = 'Show App Key and username'
      TabOrder = 2
      OnClick = cbShowCredentialsClick
    end
    object cbRememberPassword: TCheckBox
      Left = 110
      Top = 115
      Width = 200
      Height = 17
      Caption = 'Remember password'
      TabOrder = 3
    end
    object edPassword: TEdit
      Left = 110
      Top = 143
      Width = 300
      Height = 23
      PasswordChar = '*'
      TabOrder = 4
    end
    object edKeepAlive: TEdit
      Left = 110
      Top = 175
      Width = 70
      Height = 23
      NumbersOnly = True
      TabOrder = 5
    end
  end
  object btnOK: TButton
    Left = 276
    Top = 281
    Width = 75
    Height = 25
    Caption = 'OK'
    Default = True
    ModalResult = 1
    TabOrder = 1
  end
  object btnCancel: TButton
    Left = 357
    Top = 281
    Width = 75
    Height = 25
    Cancel = True
    Caption = 'Cancel'
    ModalResult = 2
    TabOrder = 2
  end
end
