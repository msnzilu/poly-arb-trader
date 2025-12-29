import { CheckCircle2, AlertTriangle, RefreshCw } from 'lucide-react';
import { TradeRecord } from '../../types/dashboard';

interface TradeHistoryItemProps {
    rec: TradeRecord;
}

export function TradeHistoryItem({ rec }: TradeHistoryItemProps) {
    const isExecuting = rec.status === 'EXECUTING';
    const isSuccess = rec.status === 'SUCCESS';

    return (
        <div className="glass-card-compact p-4 flex items-center justify-between group hover:bg-white/[0.02] transition-all">
            <div className="flex items-center gap-4">
                <div className={`p-2.5 rounded-xl border transition-all duration-500 ${isExecuting ? 'bg-blue-500/20 border-blue-500/40 animate-pulse' :
                        isSuccess ? 'bg-emerald-500/10 border-emerald-500/20' :
                            'bg-white/5 border-white/5 opacity-50'
                    }`}>
                    {isExecuting ? <RefreshCw size={16} className="text-blue-500 animate-spin-slow" /> :
                        isSuccess ? <CheckCircle2 size={16} className="text-emerald-500" /> :
                            <AlertTriangle size={16} className="text-slate-500" />}
                </div>
                <div>
                    <div className="flex items-center gap-3 mb-1">
                        <h4 className="text-xs font-black text-white italic tracking-tight">{rec.symbol}</h4>
                        <div className="flex items-center gap-1 text-[8px] font-black text-slate-600 uppercase tracking-tighter">
                            <span>{rec.buy_ex}</span>
                            <span>→</span>
                            <span>{rec.sell_ex}</span>
                        </div>
                        {isExecuting && (
                            <span className="flex items-center gap-1 text-[7px] font-black px-1.5 py-0.5 bg-blue-500/10 text-blue-500 border border-blue-500/20 rounded uppercase tracking-widest active-pulse">
                                Live
                            </span>
                        )}
                    </div>
                    <p className="text-[9px] font-mono text-slate-500 uppercase tracking-widest">
                        {rec.quantity.toFixed(4)} UNITS @ {rec.buy_price.toFixed(2)}
                    </p>
                </div>
            </div>
            <div className="text-right">
                <p className={`text-xs font-black italic ${isExecuting ? 'text-blue-500' :
                        rec.profit > 0 ? 'text-emerald-500' : 'text-slate-500'
                    }`}>
                    {rec.profit > 0 ? '+' : ''}${rec.profit.toFixed(2)}
                </p>
                <p className="text-[9px] font-mono text-slate-700 uppercase">{new Date(rec.timestamp * 1000).toLocaleTimeString([], { hour: '2-digit', minute: '2-digit', second: '2-digit' })}</p>
            </div>
        </div>
    );
}
