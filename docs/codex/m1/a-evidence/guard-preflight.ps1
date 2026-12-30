$ErrorActionPreference='Stop'
$env:Path="D:\ObserverEnv\llvm\bin;D:\ObserverEnv\cmake\bin;D:\ObserverEnv\ninja;D:\ObserverEnv\git\cmd;$env:Path"
$env:CXX='clang++'
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
using System.Diagnostics;
using System.Threading;
public static class Guard {
 [DllImport("kernel32",SetLastError=true)] static extern IntPtr CreateJobObject(IntPtr a,string b);
 [DllImport("kernel32",SetLastError=true)] static extern bool SetInformationJobObject(IntPtr j,int c,byte[] b,int n);
 [DllImport("kernel32",SetLastError=true)] static extern bool QueryInformationJobObject(IntPtr j,int c,[Out] byte[] b,int n,IntPtr p);
 [DllImport("kernel32",SetLastError=true)] static extern bool AssignProcessToJobObject(IntPtr j,IntPtr p);
 [DllImport("kernel32")] static extern bool TerminateJobObject(IntPtr j,uint code);
 static IntPtr job;
 static long limit,offset;
 static byte[] read(int c,int n){
    var b=new byte[n];
    if(!QueryInformationJobObject(job,c,b,n,IntPtr.Zero)) throw new Exception("query");
    return b;
 }
 static long cpu(byte[] b){return BitConverter.ToInt64(b,0)+BitConverter.ToInt64(b,8)+offset;}
 public static string Start(int seconds){
    if(IntPtr.Size!=8) throw new Exception("x64 only");
    job=CreateJobObject(IntPtr.Zero,null);
    var b=new byte[144];
    BitConverter.GetBytes(0x2209).CopyTo(b,16);
    BitConverter.GetBytes(1048576L).CopyTo(b,24);
    BitConverter.GetBytes(224L<<20).CopyTo(b,32);
    BitConverter.GetBytes(8).CopyTo(b,40);
    BitConverter.GetBytes(1536L<<20).CopyTo(b,120);
    if(!SetInformationJobObject(job,9,b,b.Length)) throw new Exception("set "+Marshal.GetLastWin32Error());
    var proc=Process.GetCurrentProcess();
    if(!AssignProcessToJobObject(job,proc.Handle)) throw new Exception("assign "+Marshal.GetLastWin32Error());
    offset=proc.TotalProcessorTime.Ticks;
    var v=read(9,144);
    foreach(int i in new int[]{16,24,32,40,120}) if(BitConverter.ToInt64(v,i)!=BitConverter.ToInt64(b,i)) throw new Exception("limits");
    limit=seconds*10000000L;
    var t=new Thread(()=>{try{while(cpu(read(1,48))<limit) Thread.Sleep(10);}catch{} TerminateJobObject(job,99);});
    t.IsBackground=true;t.Start();
    return "readback maxActive=8 WSmax=224MiB commitJob=1536MiB cutoff="+seconds+"s offsetTicks="+offset;
 }
 public static int Count(){return BitConverter.ToInt32(read(1,48),36);}
 public static string Stats(){
    var b=read(1,48);
    return "cpu_s_with_startup_allowance="+(cpu(b)/1e7)+" processes="+Count()+" active="+BitConverter.ToInt32(b,40)+" peak_job_commit_bytes="+BitConverter.ToInt64(read(9,144),136);
 }
}
'@
[Guard]::Start(40)
$count=[Guard]::Count()
cmake --version
if($LASTEXITCODE -ne 0 -or [Guard]::Count() -le $count){throw 'child not counted'}
[Guard]::Stats()
