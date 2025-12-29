'use client';

import { useState, useEffect, useCallback, useRef } from 'react';
import { useRouter } from 'next/navigation';
import {
  Layers,
  LogOut,
  Shield,
  Search,
  DollarSign,
  TrendingUp,
  Percent,
  Activity
} from 'lucide-react';
import { useAuth } from './context/AuthContext';
import { StatusData, Opportunity, LogEntry } from '../types/dashboard';

// Components
import { StatCard } from '../components/dashboard/StatCard';
import { DemoToggle } from '../components/dashboard/DemoToggle';
import { StatusBanner } from '../components/dashboard/StatusBanner';
import { BalanceChart } from '../components/dashboard/BalanceChart';
import { ExchangeCard } from '../components/dashboard/ExchangeCard';
import { OpportunityCard } from '../components/dashboard/OpportunityCard';
import { TradeHistoryItem } from '../components/dashboard/TradeHistoryItem';
import { TelemetryLog } from '../components/dashboard/TelemetryLog';
import { TotalBalanceCard } from '../components/dashboard/TotalBalanceCard';
import { SettingsModal } from '../components/modals/SettingsModal';

export default function Dashboard() {
  const { user, isAdmin, logout } = useAuth();
  const router = useRouter();
  const [data, setData] = useState<StatusData | null>(null);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);
  const [lastUpdate, setLastUpdate] = useState<Date>(new Date());

  const [expandedExchanges, setExpandedExchanges] = useState<Record<string, boolean>>({ 'Binance': true });
  const [editExchange, setEditExchange] = useState<string | null>(null);
  const [saving, setSaving] = useState(false);
  const [saveKeys, setSaveKeys] = useState<{ key: string, secret: string }>({ key: '', secret: '' });
  const [logs, setLogs] = useState<LogEntry[]>([]);
  const [sessionOpps, setSessionOpps] = useState<Opportunity[]>([]);
  const pollingRef = useRef<NodeJS.Timeout | null>(null);
  const sessionOppsRef = useRef<Opportunity[]>([]);
  const lastStatusRef = useRef<string>('');

  const fetchData = useCallback(async () => {
    if (!user) return;

    try {
      const apiUrl = process.env.NEXT_PUBLIC_API_URL || 'http://localhost:8080';
      const response = await fetch(`${apiUrl}/api/status`, { credentials: 'include' });

      if (response.status === 401) {
        logout();
        return;
      }

      if (!response.ok) throw new Error('Backend connection failed');
      const json: StatusData = await response.json();

      if (json.status && json.status !== lastStatusRef.current) {
        setLogs(prev => [{
          id: 'status-' + Date.now(),
          msg: `SYSTEM: ${json.status}`,
          time: new Date().toLocaleTimeString(),
          type: 'info' as const
        }, ...prev].slice(0, 50));
        lastStatusRef.current = json.status;
      }

      // Update logs and session history without triggering loops
      if (json.opportunities.length > 0) {
        const newOpportunities = json.opportunities.filter(opp =>
          !sessionOppsRef.current.some(s => s.symbol === opp.symbol && s.buy === opp.buy && Math.abs(s.profit_pct - opp.profit_pct) < 0.01)
        );

        if (newOpportunities.length > 0) {
          const newLogs = newOpportunities.map(opp => ({
            id: Math.random().toString(36).substr(2, 9),
            msg: `OPPORTUNITY: ${opp.symbol} detected on ${opp.buy}/${opp.sell} (+${opp.profit_pct.toFixed(2)}%)`,
            time: new Date().toLocaleTimeString(),
            type: 'success' as const
          }));

          setLogs(prev => [...newLogs, ...prev].slice(0, 50));
          setSessionOpps(prev => {
            const updated = [...newOpportunities, ...prev].slice(0, 20);
            sessionOppsRef.current = updated;
            return updated;
          });
        }
      }

      setData(prev => {
        // Deep compare simple stats to avoid unnecessary re-renders
        if (prev &&
          prev.stats.scans === json.stats.scans &&
          prev.stats.profit === json.stats.profit &&
          prev.opportunities.length === json.opportunities.length &&
          JSON.stringify(prev.exchanges) === JSON.stringify(json.exchanges)) {
          return prev;
        }
        setLastUpdate(new Date());
        return json;
      });
      setError(null);
    } catch (err: any) {
      setLogs(prev => {
        if (prev.length > 0 && prev[0].msg.includes(err.message)) return prev;
        return [{
          id: 'err-' + Date.now(),
          msg: `SYSTEM: ${err.message}`,
          time: new Date().toLocaleTimeString(),
          type: 'warn' as const
        }, ...prev].slice(0, 50);
      });
      setError(err.message);
    } finally {
      setLoading(false);
    }
  }, [user, logout]);

  const toggleDemo = useCallback(async () => {
    try {
      const apiUrl = process.env.NEXT_PUBLIC_API_URL || 'http://localhost:8080';
      const resp = await fetch(`${apiUrl}/api/toggle_demo`, {
        method: 'POST',
        credentials: 'include'
      });
      if (resp.ok) fetchData();
    } catch (e) {
      console.error("Failed to toggle demo:", e);
    }
  }, [fetchData]);

  useEffect(() => {
    fetchData();
    pollingRef.current = setInterval(fetchData, 3000);

    return () => {
      if (pollingRef.current) clearInterval(pollingRef.current);
    };
  }, [fetchData]);

  const toggleExchange = (name: string) => {
    setExpandedExchanges(prev => ({ ...prev, [name]: !prev[name] }));
  };

  const handleOpenEdit = (name: string) => {
    setEditExchange(name);
    setSaveKeys({ key: '', secret: '' });
  };

  const handleSaveKeys = async (e: React.FormEvent) => {
    e.preventDefault();
    setSaving(true);
    try {
      const apiUrl = process.env.NEXT_PUBLIC_API_URL || 'http://localhost:8080';
      const formData = new URLSearchParams();
      formData.append('target', editExchange!);
      formData.append('key', saveKeys.key);
      formData.append('secret', saveKeys.secret);

      const response = await fetch(`${apiUrl}/api/settings`, {
        method: 'POST',
        headers: {
          'Content-Type': 'application/x-www-form-urlencoded',
        },
        credentials: 'include',
        body: formData.toString(),
      });

      if (response.ok) {
        setLogs(prev => [{
          id: 'set-' + Date.now(),
          msg: `CONFIG: ${editExchange} API keys updated successfully`,
          time: new Date().toLocaleTimeString(),
          type: 'info' as const
        }, ...prev].slice(0, 50));
        setEditExchange(null);
        fetchData();
      } else {
        throw new Error('Failed to update keys');
      }
    } catch (err: any) {
      alert(err.message);
    } finally {
      setSaving(false);
    }
  };

  if (loading && !data) {
    return (
      <div className="flex items-center justify-center min-h-screen bg-[#030712]">
        <div className="animate-spin rounded-full h-12 w-12 border-t-2 border-b-2 border-blue-500"></div>
      </div>
    );
  }

  return (
    <main className="container mx-auto px-4 py-8 max-w-6xl relative">
      <div className="blob -top-20 -left-20"></div>
      <div className="blob top-1/2 -right-20 animate-delay-2000"></div>

      {/* Header */}
      <div className="flex flex-col sm:flex-row justify-between items-start sm:items-end gap-6 mb-8 lg:mb-12">
        <div className="w-full sm:w-auto">
          <div className="flex items-center gap-3 mb-2">
            <div className="p-1.5 bg-blue-600 rounded-lg shadow-lg shadow-blue-600/20">
              <Layers className="text-white" size={20} />
            </div>
            <h1 className="text-xl sm:text-2xl font-black tracking-tighter text-white uppercase italic">
              ArbBot<span className="text-blue-500">Terminal</span>
            </h1>
          </div>
          <div className="flex flex-wrap items-center gap-4">
            <div className="flex items-center gap-2">
              <div className="h-1.5 w-1.5 rounded-full bg-emerald-500 animate-pulse"></div>
              <p className="text-[9px] sm:text-[10px] font-black text-slate-500 uppercase tracking-[0.2em]">
                System Active // Operator: <span className="text-white">{user || '---'}</span>
              </p>
            </div>
            {isAdmin && (
              <button
                onClick={() => router.push('/admin')}
                className="flex items-center gap-1.5 px-2 py-1 bg-blue-500/10 hover:bg-blue-500/20 rounded border border-blue-500/20 transition-all group"
              >
                <Shield size={10} className="text-blue-500" />
                <span className="text-[8px] font-black text-blue-500 uppercase tracking-widest">Operator Management</span>
              </button>
            )}
            <button
              onClick={logout}
              className="flex items-center gap-1.5 px-2 py-1 bg-white/5 hover:bg-red-500/10 rounded border border-white/5 hover:border-red-500/20 transition-all group"
            >
              <LogOut size={10} className="text-slate-500 group-hover:text-red-500" />
              <span className="text-[8px] font-black text-slate-500 group-hover:text-red-500 uppercase tracking-widest">Terminate Session</span>
            </button>
          </div>
        </div>

        <div className="w-full sm:w-auto flex flex-wrap items-center justify-between sm:justify-end gap-6 border-t sm:border-t-0 border-white/5 pt-4 sm:pt-0">
          <DemoToggle active={data?.paper_trading} onToggle={toggleDemo} />

          <div className="hidden sm:block text-right">
            <p className="text-[9px] font-black text-slate-600 uppercase tracking-widest mb-1">Last Telemetry</p>
            <p className="text-[10px] sm:text-xs font-mono font-bold text-blue-400">{lastUpdate.toLocaleTimeString()}</p>
          </div>
        </div>
      </div>

      <div className="mb-8">
        <TotalBalanceCard exchanges={data?.exchanges} isDemo={data?.paper_trading} />
      </div>

      <div className="grid grid-cols-1 lg:grid-cols-12 gap-6 lg:gap-8">
        {/* Sidebar: Exchanges & Stats (Stacks below on mobile or stays as sidebar on desktop) */}
        <div className="lg:col-span-4 space-y-6 lg:order-1 order-2">
          <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-2 gap-3 sm:gap-4">
            <StatCard label="Profit" value={`$${data?.stats.profit.toFixed(2)}`} icon={DollarSign} color="emerald" />
            <StatCard label="Efficiency" value={`${data?.stats.executed ? (data.stats.profit / data.stats.executed).toFixed(2) : '0.00'}`} icon={TrendingUp} color="blue" />
            <StatCard label="Success Rate" value={`${data?.stats.found ? ((data.stats.executed / data.stats.found) * 100).toFixed(1) : '0'}%`} icon={Percent} color="yellow" />
            <StatCard label="Scans" value={data?.stats.scans} icon={Activity} color="blue" />
          </div>

          <BalanceChart exchanges={data?.exchanges} />

          <div className="space-y-4">
            <div className="flex justify-between items-center px-1">
              <h2 className="text-[10px] font-black text-slate-500 uppercase tracking-[0.3em]">Market Connectivity</h2>
              <span className="text-[9px] font-black text-blue-500 uppercase">{data?.exchanges.length} Units</span>
            </div>

            <div className="space-y-2 max-h-[300px] sm:max-h-[400px] lg:max-h-[600px] overflow-y-auto pr-2 custom-scrollbar">
              {data?.exchanges.map((ex) => (
                <ExchangeCard
                  key={ex.name}
                  ex={ex}
                  isExpanded={expandedExchanges[ex.name]}
                  paperTrading={data?.paper_trading}
                  onToggle={toggleExchange}
                  onConfigure={handleOpenEdit}
                />
              ))}
            </div>
          </div>
        </div>

        {/* Right Column: Opportunities Feed (Top on mobile) */}
        <div className="lg:col-span-8 flex flex-col h-full lg:order-2 order-1">
          <div className="flex items-center justify-between mb-6 px-1">
            <h2 className="text-[10px] font-black text-slate-500 uppercase tracking-[0.3em]">Arbitrage Pipeline</h2>
            <div className="flex items-center gap-6">
              <div className="hidden sm:flex items-center gap-2">
                <Search size={14} className="text-slate-600" />
                <span className="text-[10px] font-mono text-slate-700 uppercase">Scanning 284 pairs...</span>
              </div>
              <div className="flex items-center gap-2 px-2 py-1 bg-blue-500/10 rounded-full">
                <Shield size={10} className="text-blue-500" />
                <span className="text-[9px] font-black text-blue-500 uppercase">Secured</span>
              </div>
            </div>
          </div>

          <div className="flex-1 space-y-4">
            {data?.opportunities.length === 0 ? (
              <StatusBanner status={data?.status} />
            ) : (
              data?.opportunities.map((opp, i) => (
                <OpportunityCard key={i} opp={opp} index={i} />
              ))
            )}
          </div>

          <div className="mt-8">
            <div className="flex items-center justify-between mb-6 px-1">
              <h2 className="text-[10px] font-black text-slate-500 uppercase tracking-[0.3em]">Execution History</h2>
              <span className="text-[9px] font-black text-slate-600 uppercase">Last 50 Cycles</span>
            </div>

            <div className="space-y-3">
              {data?.history.length === 0 ? (
                <div className="glass-card p-8 text-center border-dashed border-white/5">
                  <p className="text-[10px] font-mono text-slate-700 uppercase tracking-widest">No finalized executions recorded for this session</p>
                </div>
              ) : (
                data?.history.map((trade) => (
                  <TradeHistoryItem key={trade.id} rec={trade} />
                ))
              )}
            </div>
          </div>
        </div>
      </div>

      {/* API Key Modal */}
      {editExchange && (
        <SettingsModal
          exchangeName={editExchange}
          isSaving={saving}
          saveKeys={saveKeys}
          isExchangeInitialized={!!data?.exchanges.find(ex => ex.name === editExchange)?.initialized}
          onClose={() => setEditExchange(null)}
          onSave={handleSaveKeys}
          setSaveKeys={setSaveKeys}
        />
      )}

      <TelemetryLog logs={logs} />
    </main>
  );
}

