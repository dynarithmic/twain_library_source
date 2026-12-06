unit dtwexam1;
{ Illustrates a simple Native mode acquisition using the DTWAIN library.
   The application will allow DTWAIN to control the message loop }
interface

uses
  Windows, Messages, SysUtils, Classes, Graphics, Controls, Forms, Dialogs,
  Menus, DTWAIN32U, ExtCtrls, Clipbrd;

type
  TForm1 = class(TForm)
    MainMenu1: TMainMenu;
    Image1: TImage;
    procedure RetrieveDib(Sender: TObject);
    procedure ExitApp(Sender: TObject);
  private
    { Private declarations }
  public
    { Public declarations }
  end;

var
  Form1: TForm1;

implementation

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
                           UserData: LongInt): LRESULT; stdcall;
var
  Buffer: array[0..255] of WideChar;
  NotificationName: string;
begin
  FillChar(Buffer, SizeOf(Buffer), 0);

  DTWAIN_GetTwainNameFromConstant(
    DTWAIN_CONSTANT_DTWAIN_TN,
    LongInt(wParam),
    @Buffer[0],
    Length(Buffer)
  );

  NotificationName := string(PWideChar(@Buffer[0]));

  if NotificationName = '' then
    NotificationName := 'DTWAIN internal notification';

  WriteLn(NotificationName, ' (', wParam, ')');
  Flush(Output);

  Result := 1;
end;

{$R *.DFM}
procedure TForm1.RetrieveDib(Sender: TObject);

var
   SelectedSource: DTWAIN_SOURCE;
   ErrStatus: LONG;
   AcquisitionArray: DWORD;
   SourceName, SourceDetails: DTWAIN_TSTRING;
   NumChars: LONG;
   RetCode : BOOL;
   PageCount : LONG;
begin
   { Check for Twain availability }
   if (DTWAIN_IsTwainAvailable <> 0) then
   begin
      { Initialize DTWAIN }
      if (DTWAIN_SysInitialize <> 0) then
      begin
           InitializeConsole;
           SelectedSource := DTWAIN_SelectSource2(0, 'Select Source',0,0, DTWAIN_DLG_CENTER_CURRENT_MONITOR Or DTWAIN_DLG_SORTNAMES Or DTWAIN_DLG_HIGHLIGHTFIRST);
           if SelectedSource <> 0 then
           begin
              DTWAIN_EnableMsgNotify(1);
              DTWAIN_SetCallback(@TwainCallbackProc, 0);
              { Open the source }
              DTWAIN_OpenSource(SelectedSource);
              { Acquire a BMP image }

              RetCode := DTWAIN_AcquireFile(
                          SelectedSource,    { the Source }
                          'test.bmp',        { File name to save }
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
                  Application.MessageBox('TWAIN Acquisition Failed!',
                                         'Twain Error', MB_ICONSTOP );
              end
              else
              begin
                  PageCount := DTWAIN_GetFileSavePageCount(SelectedSource);
                  if (PageCount = 0) then
                  begin
                    { user canceled or no page acquired }
                    Application.MessageBox('User canceled acquisition',
                                         'Twain Information', MB_ICONSTOP );
                  end
                  else
                  begin
                    { display image }
                    Image1.Picture.LoadFromFile('test.bmp');
                  end;
              end;
           end;
           { close all sources, sessions, and DTWAIN itself }
           DTWAIN_SysDestroy();
           CloseFile(Output);
           FreeConsole;
      end
   end
end;

procedure TForm1.ExitApp(Sender: TObject);
begin
     Application.Terminate;
end;

end.