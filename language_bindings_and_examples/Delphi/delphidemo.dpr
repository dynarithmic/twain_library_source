program delphidemo;

{ Define DTWAIN_DYNAMIC in project options for explicit loading.
  Otherwise use the architecture-specific Unicode implicit binding. }

{$APPTYPE CONSOLE}

uses
  System.SysUtils,
  Windows,
  Messages,
{$IFDEF DTWAIN_DYNAMIC}
  dtwain_dynamic;
{$ELSE}
  {$IFDEF WIN64}
  dtwain64u;
  {$ELSE}
  dtwain32u;
  {$ENDIF}
{$ENDIF}

var
{$IFDEF DTWAIN_DYNAMIC}
  API: TDTWAINAPI;
  DLLName: string;
{$ENDIF}
  SelectedSource: DTWAIN_SOURCE;
  ErrStatus: LONG;
  PageCount : LONG;
  RetCode : BOOL;

  procedure InitializeConsole;
  begin
    if AllocConsole then
    begin
      AssignFile(Output, 'CONOUT$');
      Rewrite(Output);
      SetConsoleTitle('DTWAIN Notifications');
    end;
  end;

  function TwainCallbackProc(wParam: WPARAM;
                             lParam: LPARAM;
                             UserData: Int64): LRESULT; stdcall;
  var
    Buffer: array[0..255] of WideChar;
    NotificationName: string;
  begin
    FillChar(Buffer, SizeOf(Buffer), 0);

    {$IFDEF DTWAIN_DYNAMIC}
    with TDTWAINAPI(Pointer(NativeInt(UserData))) do
    {$ENDIF}
    DTWAIN_GetTwainNameFromConstant(
      DTWAIN_CONSTANT_DTWAIN_TN,
      LongInt(wParam),
      @Buffer[0],
      Length(Buffer));

    NotificationName := string(PWideChar(@Buffer[0]));

    if NotificationName = '' then
      NotificationName := 'DTWAIN internal notification';

    WriteLn(NotificationName, ' (', wParam, ')');
    Flush(Output);

    Result := 1;
  end;

begin
  try
    {$IFDEF DTWAIN_DYNAMIC}
    {$IFDEF WIN64}
    DLLName := 'dtwain64u.dll';
    {$ELSE}
    DLLName := 'dtwain32u.dll';
    {$ENDIF}

    WriteLn('Loading ', DLLName, '...');

    API := TDTWAINAPI.Create(DLLName);

    try
      WriteLn('DTWAIN DLL successfully loaded.');
      with API do
    {$ENDIF}
    begin
      if DTWAIN_SysInitialize() = 0 then
        raise Exception.Create('DTWAIN initialization failed.');

      try
        InitializeConsole;
        SelectedSource := DTWAIN_SelectSource2(0, 'Select Source',0,0,
                           DTWAIN_DLG_CENTER_CURRENT_MONITOR Or
                           DTWAIN_DLG_SORTNAMES Or DTWAIN_DLG_HIGHLIGHTFIRST);

        if SelectedSource <> 0 then
        begin
          {$IFDEF DTWAIN_DYNAMIC}
          DTWAIN_SetCallback64(@TwainCallbackProc, Int64(NativeInt(API)));
          {$ELSE}
          DTWAIN_SetCallback64(@TwainCallbackProc, 0);
          {$ENDIF}
          try
            DTWAIN_EnableMsgNotify(1);

          RetCode := DTWAIN_AcquireFile(
                      SelectedSource,    { the Source }
                      'd:\saved_images\test.bmp',        { File name to save }
                      DTWAIN_BMP,        { Image format }
                      DTWAIN_USELONGNAME, { File action constants }
                      DTWAIN_PT_DEFAULT, { default pixel type }
                      DTWAIN_ACQUIREALL, { get all documents }
                      1,              { show the UI }
                      1,              { close Source when done }
                      @ErrStatus);    { Error status }
           if (RetCode = 0) then
           begin
              { didn't work }
            WriteLn('TWAIN Acquisition Failed!')
          end
          else
          begin
              PageCount := DTWAIN_GetFileSavePageCount(SelectedSource);
              if (PageCount = 0) then
              begin
                { user canceled or no page acquired }
                WriteLn('User canceled acquisition');
              end
          end;
          finally
            DTWAIN_EnableMsgNotify(0);
            DTWAIN_SetCallback64(nil, 0);
          end;
        end
        else
          WriteLn('No source selected.');
      finally
        DTWAIN_SysDestroy();
        WriteLn('DTWAIN shut down.');
      end;
    end;
    {$IFDEF DTWAIN_DYNAMIC}
    finally
      API.Free;
      WriteLn('DTWAIN DLL unloaded.');
    end;
    {$ENDIF}

  except
    on E: Exception do
      WriteLn(E.ClassName, ': ', E.Message);
  end;

  WriteLn;
  WriteLn('Press Enter to exit...');
  ReadLn;
end.

