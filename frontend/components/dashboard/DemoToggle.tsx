interface DemoToggleProps {
    active: boolean | undefined;
    onToggle: () => void;
}

export function DemoToggle({ active, onToggle }: DemoToggleProps) {
    return (
        <div className={`flex items-center gap-3 px-4 py-2 rounded-xl border transition-all duration-500 ${active ? 'bg-amber-500/10 border-amber-500/30' : 'bg-white/5 border-white/5'}`}>
            <div className="flex flex-col items-end">
                <span className={`text-[9px] font-black uppercase tracking-widest ${active ? 'text-amber-500' : 'text-slate-500'}`}>
                    {active ? 'Demo Mode active' : 'Real Funds ready'}
                </span>
                <span className="text-[7px] font-mono text-slate-600 uppercase">Simulator</span>
            </div>
            <button
                onClick={onToggle}
                className={`relative inline-flex h-5 w-10 items-center rounded-full transition-colors focus:outline-none ${active ? 'bg-amber-500' : 'bg-slate-700'}`}
            >
                <span className={`inline-block h-3 w-3 transform rounded-full bg-white transition-transform ${active ? 'translate-x-6' : 'translate-x-1'}`} />
            </button>
        </div>
    );
}
