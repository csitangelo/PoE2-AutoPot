/* Extract trusted, build-time ZIP overlay to a fresh temporary directory.
 * Footer: ASCII APMAP001, followed by little-endian uint64 ZIP length.
 * Windows 10/11 system tar is used; never resolves an executable via PATH. */
IMP BOOL ReadFile(HANDLE,void*,DWORD,DWORD*,void*);
IMP BOOL GetFileSizeEx(HANDLE,long long*);
IMP BOOL SetFilePointerEx(HANDLE,long long,long long*,DWORD);
IMP BOOL CreateDirectoryW(const WCHAR*,void*);
IMP UINT GetSystemDirectoryW(WCHAR*,UINT);
IMP int SHFileOperationW(void*);
typedef struct {HWND hwnd; UINT op; const WCHAR *from,*to; WORD flags; BOOL aborted; HANDLE mappings; const WCHAR *title;} AP_FILEOP;
static WCHAR mapRuntimeDir[1024];
static void cleanMapPayload(void){
 if(!mapRuntimeDir[0])return;
 static WCHAR path[1026];path[0]=0;appendWide(path,1024,mapRuntimeDir);int n=0;while(path[n])n++;path[n+1]=0;
 AP_FILEOP op={0};op.op=3;op.from=path;op.flags=0x0414;
 if(SHFileOperationW(&op)||op.aborted)line("Temporary map runtime cleanup incomplete.");
 mapRuntimeDir[0]=0;
}
static int exactRead(HANDLE f,void *p,DWORD n){DWORD got=0;return ReadFile(f,p,n,&got,NULL)&&got==n;}
static int extractMapPayload(WCHAR *exe){
 static WCHAR self[1024],tmp[1024],zip[1024],tar[1024],cmd[3400];static BYTE buf[65536];
 HANDLE in=BAD_HANDLE,outFile=BAD_HANDLE;long long size=0;U64 zipSize=0;int ok=0;BYTE footer[16];DWORD n=GetModuleFileNameW(NULL,self,1024);
 if(!n||n>=1024)goto done;
 in=CreateFileW(self,0x80000000UL,1,NULL,3,0x80,NULL);if(in==BAD_HANDLE)goto done;
 if(!GetFileSizeEx(in,&size)||size<16||!SetFilePointerEx(in,size-16,NULL,0)||!exactRead(in,footer,16))goto done;
 for(int i=0;i<8;i++)if(footer[i]!=(BYTE)"APMAP001"[i])goto done;
 for(int i=0;i<8;i++)zipSize|=((U64)footer[i+8])<<(8*i);
 if(zipSize<22||zipSize>1073741824ULL||zipSize>(U64)(size-16))goto done;
 if(!SetFilePointerEx(in,size-16-(long long)zipSize,NULL,0))goto done;
 n=GetTempPathW(1024,tmp);if(!n||n>=900||!GetTempFileNameW(tmp,L"APM",0,mapRuntimeDir))goto done;
 if(!DeleteFileW(mapRuntimeDir)||!CreateDirectoryW(mapRuntimeDir,NULL)){mapRuntimeDir[0]=0;goto done;}
 zip[0]=0;if(!appendWide(zip,1024,mapRuntimeDir)||!appendWide(zip,1024,L"\\payload.zip"))goto done;
 outFile=CreateFileW(zip,0x40000000UL,0,NULL,1,0x80,NULL);if(outFile==BAD_HANDLE)goto done;
 for(U64 left=zipSize;left;){DWORD count=left>sizeof(buf)?sizeof(buf):(DWORD)left,written=0;if(!exactRead(in,buf,count)||!WriteFile(outFile,buf,count,&written,NULL)||written!=count)goto done;left-=count;}
 CloseHandle(outFile);outFile=BAD_HANDLE;CloseHandle(in);in=BAD_HANDLE;
 n=GetSystemDirectoryW(tar,1024);if(!n||n>=1000||!appendWide(tar,1024,L"\\tar.exe")||GetFileAttributesW(tar)==0xffffffffUL)goto done;
 cmd[0]=0;if(!appendWide(cmd,3400,L"\"")||!appendWide(cmd,3400,tar)||!appendWide(cmd,3400,L"\" -xf \"")||!appendWide(cmd,3400,zip)||!appendWide(cmd,3400,L"\" -C \"")||!appendWide(cmd,3400,mapRuntimeDir)||!appendWide(cmd,3400,L"\""))goto done;
 STARTINFO si={0};si.cb=sizeof(si);PROCINFO pi={0};if(!CreateProcessW(tar,cmd,NULL,NULL,0,0x08000000UL,NULL,mapRuntimeDir,&si,&pi))goto done;
 CloseHandle(pi.thread);DWORD status=WaitForSingleObject(pi.process,0xffffffffUL),code=1;GetExitCodeProcess(pi.process,&code);CloseHandle(pi.process);
 if(status!=0||code!=0)goto done;
 DeleteFileW(zip);exe[0]=0;if(!appendWide(exe,1024,mapRuntimeDir)||!appendWide(exe,1024,L"\\PoeRedux.exe")||GetFileAttributesW(exe)==0xffffffffUL)goto done;
 ok=1;
 done:if(in!=BAD_HANDLE)CloseHandle(in);if(outFile!=BAD_HANDLE)CloseHandle(outFile);if(!ok)cleanMapPayload();return ok;
}
