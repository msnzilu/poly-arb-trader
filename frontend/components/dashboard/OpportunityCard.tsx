import { Zap, ArrowDownLeft, ArrowUpRight } from 'lucide-react';
import { Opportunity } from '../../types/dashboard';

interface OpportunityCardProps {
    opp: Opportunity;
    index: number;
}

export function OpportunityCard({ opp, index }: OpportunityCardProps) {
    return (
        <div className="glass-card p-5 group hover:border-blue-500/20 transition-all duration-300 animate-in slide-in-from-right-4" style={{ animationDelay: `${index * 100}ms` }}>
            <div className="flex flex-col sm:flex-row items-start sm:items-center justify-between gap-4">
                <div className="flex items-center gap-4">
                    <div className="bg-white/5 p-3 rounded-xl border border-white/5">
                        <Zap size={20} className="text-yellow-500" />
                    </div>
                    <div>
                        <div className="flex items-center gap-2 mb-1">
                            <h3 className="text-lg font-black text-white italic">{opp.symbol}</h3>
                            <span className="text-[10px] font-black px-2 py-0.5 bg-emerald-500/10 text-emerald-500 rounded uppercase tracking-tighter">
                                +{opp.profit_pct.toFixed(2)}%
                            </span>
                        </div>
                        <div className="flex items-center gap-2 text-[10px] font-medium text-slate-500 uppercase tracking-widest">
                            <ArrowDownLeft size={10} className="text-blue-500" />
                            <span>Buy: <span className="text-white">{opp.buy}</span> @ {opp.buy_price.toFixed(2)}</span>
                        </div>
                    </div>
                </div>
                <div className="flex flex-row sm:flex-col items-center sm:items-end justify-between w-full sm:w-auto gap-4 sm:gap-1">
                    <div className="flex items-center gap-2 text-[10px] font-medium text-slate-500 uppercase tracking-widest">
                        <span>Sell: <span className="text-white">{opp.sell}</span> @ {opp.sell_price.toFixed(2)}</span>
                        <ArrowUpRight size={10} className="text-emerald-500" />
                    </div>
                    <p className="text-xs font-black text-white italic">Est. Profit: <span className="text-emerald-500">${opp.est_profit.toFixed(2)}</span></p>
                </div>
            </div>
        </div>
    );
}
