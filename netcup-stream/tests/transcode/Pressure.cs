using System;
using System.IO;
using System.Threading;
using System.Diagnostics;
class Pressure
{
    static int Main(string[] args)
    {
        int i=0;
        double prior=0, total=0;
        Stopwatch t=Stopwatch.StartNew();
        Transcode.Encode(args[0], delegate(byte[] b,double duration,double progress){
            if (i==0){
                Console.WriteLine("First segment after {0} ms",t.ElapsedMilliseconds);
                string temp=Directory.GetDirectories(Path.GetTempPath(),"Netcup-Encode-*")[0];
                Thread.Sleep(2100);
                int n1=Directory.GetFiles(temp).Length;
                Thread.Sleep(900);
                int n2=Directory.GetFiles(temp).Length;
                Console.WriteLine("Backpressure files {0} then {1}",n1,n2);
                if(n1!=n2 || n2>32)throw new Exception("Unbounded buffering");
            }
            if(progress<prior || progress<0 || progress>1 || duration>2.001 || duration<=0) throw new Exception("Bad callback");
            prior=progress;
            total+=duration;
            i++;
        },CancellationToken.None);
        Console.WriteLine("Complete, {0} s {1} items {2} progress",total,i,prior);
        if(i<1 || prior!=1) throw new Exception("Missing final segment");
        return 0;
    }
}