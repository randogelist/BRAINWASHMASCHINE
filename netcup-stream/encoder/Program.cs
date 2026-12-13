using System;
using System.Windows.Forms;
using System.Runtime.InteropServices;
using System.Threading;
public static class Program
{
    [DllImport("user32.dll")] static extern bool SetProcessDPIAware();
    [STAThread] public static int Main(string[] args)
    {
#if CLI
        try {
            if(args.Length==1 && args[0]=="status"){Console.WriteLine(Broadcast.Status());return 0;}
            if(args.Length==1 && args[0]=="stop"){Broadcast.Stop();return 0;}
            if(args.Length<2 || args[0]!="send"){Console.WriteLine("StreamTool status | stop | send file1 [file2 ...]");return 2;}
            var c=new CancellationTokenSource();
            Console.CancelKeyPress+=delegate(object o, ConsoleCancelEventArgs e){e.Cancel=true;c.Cancel();};
            Broadcast.Send(new System.Collections.Generic.List<string>(args).GetRange(1,args.Length-1).ToArray(),
                (index,fraction,buffer,status)=>Console.WriteLine("{0:HH:mm:ss.fff}   clip {1}   {2,5:0.0}%   {3:0.0}s queued   {4}",DateTime.Now,index+1,fraction*100,buffer,status),c.Token);
            return 0;
        }catch(Exception e){Console.Error.WriteLine(e.Message);return 1;}
#else
        SetProcessDPIAware();
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Application.Run(new QueueWindow());
        return 0;
#endif
    }
}
