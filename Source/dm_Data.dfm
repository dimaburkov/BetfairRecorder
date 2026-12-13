object dmData: TdmData
  Height = 200
  Width = 360
  object FDConnection: TFDConnection
    Params.Strings = (
      'DriverID=SQLite'
      'ForeignKeys=On'
      'JournalMode=WAL'
      'LockingMode=Normal')
    LoginPrompt = False
    Left = 56
    Top = 32
  end
  object FDPhysSQLiteDriverLink: TFDPhysSQLiteDriverLink
    EngineLinkage = slStatic
    Left = 200
    Top = 32
  end
  object FDGUIxWaitCursor: TFDGUIxWaitCursor
    Provider = 'Forms'
    Left = 200
    Top = 104
  end
end
