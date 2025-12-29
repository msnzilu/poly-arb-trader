import React from 'react';
import { Wallet, TrendingUp, ArrowUpRight } from 'lucide-react';
import { Exchange } from '../../types/dashboard';

interface TotalBalanceCardProps {
    exchanges: Exchange[] | undefined;
    isDemo?: boolean;
}

export const TotalBalanceCard: React.FC<TotalBalanceCardProps> = ({ exchanges, isDemo }) => {
    const prices: Record<string, number> = {
        'USD': 1, 'USDT': 1, 'USDC': 1,
        'BTC': 48500, 'ETH': 2650, 'SOL': 105.5,
        'DOGE': 0.165, 'PEPE': 0.00001
    };

    const assetTotals = exchanges?.reduce((acc: Record<string, number>, ex) => {
        Object.entries(ex.balances).forEach(([asset, amount]) => {
            const upAsset = asset.toUpperCase();
            acc[upAsset] = (acc[upAsset] || 0) + amount;
        });
        return acc;
    }, {}) || {};

    const totalUsdValue = Object.entries(assetTotals).reduce((sum, [asset, amount]) => {
        return sum + (amount * (prices[asset] || 0));
    }, 0);

    // Get top 3 assets by value, excluding USD/USDT from the high-level slots if we want,
    // but usually user wants to see their biggest bags.
    const sortedAssets = Object.entries(assetTotals)
        .filter(([asset]) => asset !== 'USD' && asset !== 'USDT')
        .sort((a, b) => (b[1] * (prices[b[0]] || 0)) - (a[1] * (prices[a[0]] || 0)))
        .slice(0, 2);

    return (
        <div className="relative overflow-hidden glass-card p-6 group hover:border-blue-500/30 transition-all duration-500">
            {/* Background decoration */}
            <div className="absolute top-0 right-0 -mr-8 -mt-8 w-32 h-32 bg-blue-500/10 rounded-full blur-3xl group-hover:bg-blue-500/20 transition-colors duration-500"></div>

            <div className="relative flex flex-col sm:flex-row items-start sm:items-center justify-between gap-6">
                <div className="flex items-center gap-5">
                    <div className="p-4 bg-gradient-to-br from-blue-500 to-indigo-600 rounded-2xl shadow-lg shadow-blue-500/20 group-hover:scale-110 transition-transform duration-500">
                        <Wallet size={24} className="text-white" />
                    </div>
                    <div>
                        <div className="flex items-center gap-2 mb-1">
                            <h3 className="text-[10px] font-black text-slate-500 uppercase tracking-[0.2em]">Total Portfolio Value</h3>
                            {isDemo && (
                                <span className="text-[7px] font-black px-1.5 py-0.5 bg-amber-500/10 text-amber-500 rounded border border-amber-500/20 uppercase tracking-tighter">Simulated</span>
                            )}
                        </div>
                        <div className="flex items-baseline gap-2">
                            <span className="text-3xl font-black text-white italic tracking-tight">
                                ${totalUsdValue.toLocaleString(undefined, { minimumFractionDigits: 2, maximumFractionDigits: 2 })}
                            </span>
                            <span className="text-xs font-bold text-emerald-500 flex items-center gap-0.5">
                                <ArrowUpRight size={12} />
                                2.4%
                            </span>
                        </div>
                    </div>
                </div>

                <div className="flex items-center gap-8 w-full sm:w-auto pt-4 sm:pt-0 border-t sm:border-t-0 border-white/5">
                    {sortedAssets.map(([asset, amount]) => (
                        <div key={asset} className="text-left sm:text-right">
                            <p className="text-[8px] font-black text-slate-600 uppercase tracking-widest mb-1">{asset}</p>
                            <p className="text-sm font-mono font-bold text-white">
                                {amount.toLocaleString(undefined, { maximumFractionDigits: asset === 'DOGE' ? 0 : 4 })}
                                <span className="text-[10px] text-slate-500"> {asset}</span>
                            </p>
                        </div>
                    ))}
                    <div className="text-left sm:text-right">
                        <p className="text-[8px] font-black text-slate-600 uppercase tracking-widest mb-1">Stablecoins</p>
                        <p className="text-sm font-mono font-bold text-white">${(assetTotals['USD'] || assetTotals['USDT'] || 0).toFixed(2)} <span className="text-[10px] text-slate-500">USD</span></p>
                    </div>
                </div>
            </div>
        </div>
    );
};
