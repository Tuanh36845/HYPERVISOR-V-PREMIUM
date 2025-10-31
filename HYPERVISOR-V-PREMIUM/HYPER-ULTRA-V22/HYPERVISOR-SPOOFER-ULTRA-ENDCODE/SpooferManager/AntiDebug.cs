using System;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Threading;

namespace SpooferManager
{
    internal class AntiDebug
    {
        // 1. Kiểm tra cờ BeingDebugged trong PEB
        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern bool CheckRemoteDebuggerPresent(IntPtr hProcess, ref bool isDebuggerPresent);

        // 3. Kỹ thuật phát hiện bẫy (INT 3)
        [DllImport("kernel32.dll", SetLastError = true, ExactSpelling = true)]
        static extern bool IsDebuggerPresent();


        public static bool IsDebuggerAttached()
        {
            // Kết hợp nhiều phương pháp để tăng độ tin cậy
            bool isDebuggerPresent = false;
            try
            {
                CheckRemoteDebuggerPresent(Process.GetCurrentProcess().Handle, ref isDebuggerPresent);
            }
            catch {}

            return isDebuggerPresent || Debugger.IsAttached || IsDebuggerPresent();
        }

        // 2. Kiểm tra thời gian thực thi (Timing Check)
        public static bool IsTimingAnomalous()
        {
            long baseline = 100; // Thời gian tối đa cho phép (miligiây)
            Stopwatch sw = Stopwatch.StartNew();

            Thread.Sleep(10);
            int calculation = Environment.ProcessorCount * Environment.TickCount;

            sw.Stop();

            return sw.ElapsedMilliseconds > baseline;
        }

        // 3. (Nâng cao) Quét tìm breakpoint `INT 3`
        private static bool ContainsInt3()
        {
            try
            {
                // Lấy con trỏ đến hàm Main của ứng dụng
                var mainMethod = typeof(Program).GetMethod("Main",
                    System.Reflection.BindingFlags.NonPublic |
                    System.Reflection.BindingFlags.Static);

                if (mainMethod != null)
                {
                    var methodBody = mainMethod.GetMethodBody();
                    if (methodBody != null)
                    {
                        var ilBytes = methodBody.GetILAsByteArray();
                        // Tìm opcode `int 3` (0xCC)
                        for (int i = 0; i < ilBytes.Length; i++)
                        {
                            if (ilBytes[i] == 0xCC)
                            {
                                return true;
                            }
                        }
                    }
                }
            }
            catch {}
            return false;
        }


        /// <summary>
        /// Chạy tất cả các kiểm tra chống gỡ lỗi. Thoát ứng dụng nếu phát hiện.
        /// </summary>
        public static void RunChecks()
        {
            if (IsDebuggerAttached())
            {
                Console.WriteLine("Debugger detected (Method 1). Exiting.");
                Environment.Exit(0);
            }

            if (IsTimingAnomalous())
            {
                Console.WriteLine("Execution timing anomaly detected (Method 2). Exiting.");
                Environment.Exit(0);
            }

            if (ContainsInt3())
            {
                 Console.WriteLine("Software breakpoint detected (Method 3). Exiting.");
                 Environment.Exit(0);
            }
        }
    }
}
