object fmMain: TfmMain
  Left = 0
  Top = 0
  Caption = 'Betfair Recorder'
  ClientHeight = 441
  ClientWidth = 784
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -12
  Font.Name = 'Segoe UI'
  Font.Style = []
  Menu = mmMain
  Position = poScreenCenter
  OnClose = FormClose
  TextHeight = 15
  object sbMain: TStatusBar
    Left = 0
    Top = 422
    Width = 784
    Height = 19
    Panels = <
      item
        Width = 70
      end
      item
        Width = 460
      end
      item
        Width = 50
      end>
  end
  object mmMain: TMainMenu
    Left = 40
    Top = 24
    object miFile: TMenuItem
      Caption = '&File'
      object miSettings: TMenuItem
        Action = actSettings
      end
      object miFileSep1: TMenuItem
        Caption = '-'
      end
      object miExit: TMenuItem
        Action = actExit
      end
    end
    object miBetfair: TMenuItem
      Caption = '&Betfair'
      object miConnect: TMenuItem
        Action = actConnect
      end
      object miDisconnect: TMenuItem
        Action = actDisconnect
      end
    end
  end
  object alMain: TActionList
    Left = 120
    Top = 24
    object actSettings: TAction
      Caption = '&Settings...'
      OnExecute = actSettingsExecute
    end
    object actExit: TAction
      Caption = 'E&xit'
      OnExecute = actExitExecute
    end
    object actConnect: TAction
      Caption = '&Connect'
      OnExecute = actConnectExecute
      OnUpdate = actConnectUpdate
    end
    object actDisconnect: TAction
      Caption = '&Disconnect'
      OnExecute = actDisconnectExecute
      OnUpdate = actDisconnectUpdate
    end
  end
  object tmKeepAlive: TTimer
    Enabled = False
    OnTimer = tmKeepAliveTimer
    Left = 200
    Top = 24
  end
end
