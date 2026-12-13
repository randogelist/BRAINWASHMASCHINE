using System;
using System.IO;
using System.Threading;
using System.Diagnostics;
class Check
{
    static int Main(string[] args)
    {
        foreach(string arg in args){
            string stem=Path.GetFileNameWithoutExtension(arg);
            int i=0;
            double prior=0;
            Stopwatch t=Stopwatch.StartNew();
            Transcode.Encode(arg, delegate(byte[] b,double duration,double progress){
                Console.WriteLine("{0} segment {1} {2} s, {3} bytes, progress {4}, time {5} ms",arg,i,duration,b.Length,progress,t.ElapsedMilliseconds);
                File.WriteAllBytes(stem+"-"+(i++)+".ts",b);
                if(progress<prior || progress<0 || progress>1 || duration>2.001 || duration<=0) throw new Exception("Bad callback");
                prior=progress;
            },CancellationToken.None);
            if(i<1 || prior!=1) throw new Exception("Missing final segment");
        }
        try {
            var c=new CancellationTokenSource();
            Transcode.Encode(args[0],delegate(byte[] b,double d,double f){c.Cancel();},c.Token);
            throw new Exception("Cancel failed");
        } catch(OperationCanceledException){Console.WriteLine("Cancelled");}
        try {
            Transcode.Encode(args[0],delegate(byte[] b,double d,double f){throw new ApplicationException("Upload error");},CancellationToken.None);
            throw new Exception("Error failed");
        } catch(ApplicationException){Console.WriteLine("Upload error handled");}
        return 0;
    }
}