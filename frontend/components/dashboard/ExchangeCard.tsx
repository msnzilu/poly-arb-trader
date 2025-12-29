import { ChevronDown, ChevronRight, Settings } from 'lucide-react';
import { Exchange } from '../../types/dashboard';

interface ExchangeCardProps {
    ex: Exchange;
    isExpanded: boolean;
    paperTrading: boolean | undefined;
    onToggle: (name: string) => void;
    onConfigure: (name: string) => void;
}

export function ExchangeCard({ ex, isExpanded, paperTrading, onToggle, onConfigure }: ExchangeCardProps) {
    return (
        <div className="glass-card-compact overflow-hidden transition-all duration-300">
            <button
                onClick={() => onToggle(ex.name)}
                className="w-full flex items-center justify-between p-4 hover:bg-white/[0.02] transition-colors"
            >
                <div className="flex items-center gap-3">
                    {isExpanded ? <ChevronDown size={14} className="text-blue-500" /> : <ChevronRight size={14} className="text-slate-600" />}
                    <span className="font-black text-sm tracking-tight text-white">{ex.name}</span>
                    {paperTrading && (
                        <span className="text-[7px] font-black px-1.5 py-0.5 bg-amber-500/20 text-amber-500 rounded-full uppercase tracking-tighter border border-amber-500/10">Simulated</span>
                    )}
                </div>
                <div className="flex items-center gap-2">
                    <span className="text-[10px] font-mono text-slate-500">${(ex.balances['USD'] || ex.balances['USDT'] || 0).toFixed(0)}</span>
                    <div className={`w-1.5 h-1.5 rounded-full ${ex.initialized ? 'bg-emerald-500 shadow-[0_0_8px_rgba(16,185,129,0.5)]' : 'bg-slate-800'}`}></div>
                </div>
            </button>

            {isExpanded && (
                <div className="px-4 pb-4 animate-in slide-in-from-top-2 duration-200">
                    <div className="grid grid-cols-2 sm:grid-cols-4 gap-2 mb-4">
                        {Object.entries(ex.balances).map(([asset, amount]) => (
                            <div key={asset} className="p-2 bg-white/5 rounded-lg">
                                <p className="text-[8px] uppercase text-slate-500 mb-1">{asset}</p>
                                <p className="text-[10px] font-mono text-white text-clip overflow-hidden">
                                    {amount < 1 && amount > 0 ? amount.toFixed(6) : amount.toFixed(2)}
                                </p>
                            </div>
                        ))}
                        {Object.keys(ex.balances).length === 0 && (
                            <div className="col-span-full p-2 bg-white/5 rounded-lg text-center">
                                <p className="text-[8px] uppercase text-slate-600">No active balances</p>
                            </div>
                        )}
                    </div>
                    <button
                        onClick={() => onConfigure(ex.name)}
                        className="w-full flex items-center justify-center gap-2 py-2 bg-blue-600/10 hover:bg-blue-600/20 text-blue-500 rounded-lg text-[10px] uppercase font-black tracking-widest transition-all"
                    >
                        <Settings size={12} />
                        Configure API
                    </button>
                </div>
            )}
        </div>
    );
}
