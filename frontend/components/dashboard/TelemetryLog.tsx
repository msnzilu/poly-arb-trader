import { Terminal as TerminalIcon } from 'lucide-react';
import { LogEntry } from '../../types/dashboard';

interface TelemetryLogProps {
    logs: LogEntry[];
}

export function TelemetryLog({ logs }: TelemetryLogProps) {
    return (
        <div className="mt-12 glass-card border-white/5 overflow-hidden">
            <div className="flex items-center justify-between px-6 py-4 bg-white/[0.02] border-b border-white/5">
                <div className="flex items-center gap-3">
                    <TerminalIcon size={14} className="text-blue-500" />
                    <h3 className="text-[10px] font-black text-white uppercase tracking-[0.2em]">System Telemetry</h3>
                </div>
                <div className="flex items-center gap-2">
                    <div className="h-1 w-12 bg-white/5 rounded-full overflow-hidden">
                        <div className="h-full bg-blue-500 animate-progress"></div>
                    </div>
                    <span className="text-[8px] font-mono text-slate-600 uppercase">Live Feed</span>
                </div>
            </div>
            <div className="p-4 h-[200px] overflow-y-auto font-mono text-[10px] custom-scrollbar space-y-1 bg-black/40">
                {logs.length === 0 && (
                    <div className="text-slate-700 italic">Initializing telemetry stream...</div>
                )}
                {logs.map((log) => (
                    <div key={log.id} className="flex gap-4 group">
                        <span className="text-slate-700 shrink-0">[{log.time}]</span>
                        <span className={`
                  ${log.type === 'success' ? 'text-emerald-500' : ''}
                  ${log.type === 'warn' ? 'text-red-500' : ''}
                  ${log.type === 'info' ? 'text-blue-400' : ''}
                `}>
                            {log.msg}
                        </span>
                    </div>
                ))}
            </div>
        </div>
    );
}
