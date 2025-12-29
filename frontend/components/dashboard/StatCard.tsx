import { LucideIcon } from 'lucide-react';

interface StatCardProps {
    label: string;
    value: string | number | undefined;
    icon: LucideIcon;
    color: 'blue' | 'emerald' | 'yellow';
}

export function StatCard({ label, value, icon: Icon, color }: StatCardProps) {
    const colorMap = {
        blue: 'text-blue-500 bg-blue-500/10',
        emerald: 'text-emerald-500 bg-emerald-500/10',
        yellow: 'text-yellow-500 bg-yellow-500/10'
    };

    return (
        <div className="glass-card-compact p-4 flex items-center gap-4 group hover:border-white/10 transition-all">
            <div className={`p-2 rounded-lg ${colorMap[color] || colorMap.blue}`}>
                <Icon size={18} />
            </div>
            <div>
                <p className="text-[9px] font-black text-slate-600 uppercase tracking-widest mb-0.5">{label}</p>
                <p className="text-xl font-black text-white italic">{value}</p>
            </div>
        </div>
    );
}
