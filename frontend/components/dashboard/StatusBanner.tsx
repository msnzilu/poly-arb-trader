import { Activity } from 'lucide-react';

interface StatusBannerProps {
    status: string | undefined;
}

export function StatusBanner({ status }: StatusBannerProps) {
    return (
        <div className="glass-card-compact p-4 flex items-center gap-4 border-dashed border-white/5 opacity-50">
            <Activity size={16} className="text-slate-700 animate-pulse" />
            <p className="text-[10px] font-mono text-slate-600 uppercase tracking-widest leading-none">
                {status || "Scanning market..."}
            </p>
        </div>
    );
}
