import { BarChart3 } from 'lucide-react';
import { Exchange } from '../../types/dashboard';

interface BalanceChartProps {
    exchanges: Exchange[] | undefined;
}

export function BalanceChart({ exchanges }: BalanceChartProps) {
    const prices: Record<string, number> = {
        'USD': 1, 'USDT': 1, 'USDC': 1,
        'BTC': 45000, 'ETH': 2500, 'SOL': 100,
        'DOGE': 0.15, 'PEPE': 0.00001, 'LINK': 15
    };

    const assetTotals = exchanges?.reduce((acc: Record<string, number>, ex) => {
        Object.entries(ex.balances).forEach(([asset, amount]) => {
            const upAsset = asset.toUpperCase();
            const value = amount * (prices[upAsset] || 0);
            acc[upAsset] = (acc[upAsset] || 0) + value;
        });
        return acc;
    }, {}) || {};

    const grandTotal = Object.values(assetTotals).reduce((sum, val) => sum + val, 0);

    // Sort assets by value and take top 3
    const sortedAssets = Object.entries(assetTotals)
        .filter(([_, value]) => value > 0)
        .sort((a, b) => b[1] - a[1])
        .slice(0, 3);

    const colors = ['bg-blue-500', 'bg-amber-500', 'bg-indigo-500'];
    const shadowColors = [
        'shadow-[0_0_8px_rgba(59,130,246,0.5)]',
        'shadow-[0_0_8px_rgba(245,158,11,0.5)]',
        'shadow-[0_0_8px_rgba(99,102,241,0.5)]'
    ];
    const dotColors = ['bg-blue-500', 'bg-amber-500', 'bg-indigo-500'];

    return (
        <div className="glass-card-compact p-5">
            <div className="flex items-center justify-between mb-4">
                <h3 className="text-[10px] font-black text-slate-500 uppercase tracking-widest">Asset Allocation</h3>
                <BarChart3 size={14} className="text-slate-600" />
            </div>
            <div className="space-y-4">
                <div className="h-2 w-full flex rounded-full overflow-hidden bg-white/5">
                    {sortedAssets.map(([asset, value], idx) => (
                        <div
                            key={asset}
                            style={{ width: `${(value / grandTotal) * 100}%` }}
                            className={`${colors[idx]} ${shadowColors[idx]}`}
                        ></div>
                    ))}
                    {(grandTotal === 0) && <div className="w-full bg-slate-800"></div>}
                </div>
                <div className="flex justify-between items-center text-[9px] font-black tracking-widest">
                    {sortedAssets.map(([asset, _], idx) => (
                        <div key={asset} className="flex items-center gap-2">
                            <div className={`w-1.5 h-1.5 rounded-full ${dotColors[idx]}`}></div>
                            <span className="text-slate-500">{asset}</span>
                        </div>
                    ))}
                </div>
            </div>
        </div>
    );
}
