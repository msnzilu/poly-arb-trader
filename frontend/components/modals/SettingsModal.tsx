import { X, Key, ShieldCheck, RefreshCw, Save } from 'lucide-react';

interface SettingsModalProps {
    exchangeName: string;
    isSaving: boolean;
    saveKeys: { key: string; secret: string };
    isExchangeInitialized: boolean;
    onClose: () => void;
    onSave: (e: React.FormEvent) => void;
    setSaveKeys: (keys: { key: string; secret: string }) => void;
}

export function SettingsModal({
    exchangeName,
    isSaving,
    saveKeys,
    isExchangeInitialized,
    onClose,
    onSave,
    setSaveKeys
}: SettingsModalProps) {
    return (
        <div className="fixed inset-0 z-50 flex items-center justify-center p-4">
            <div className="absolute inset-0 bg-[#030712]/80 backdrop-blur-md" onClick={onClose}></div>
            <div className="relative w-full max-w-md glass-card border-white/10 shadow-2xl animate-in zoom-in-95 duration-200">
                <div className="p-8">
                    <div className="flex items-center justify-between mb-8">
                        <div className="flex items-center gap-4">
                            <div className="p-3 bg-blue-600/20 rounded-xl border border-blue-500/20">
                                <Key className="text-blue-500" size={24} />
                            </div>
                            <div>
                                <h2 className="text-xl font-black text-white italic">{exchangeName}</h2>
                                <p className="text-[10px] font-black text-slate-500 uppercase tracking-widest">Configuration Panel</p>
                            </div>
                        </div>
                        <button onClick={onClose} className="p-2 hover:bg-white/5 rounded-lg transition-colors group">
                            <X size={20} className="text-slate-500 group-hover:text-white" />
                        </button>
                    </div>

                    <form onSubmit={onSave} className="space-y-6">
                        {isExchangeInitialized && (
                            <div className="p-4 bg-emerald-500/5 border border-emerald-500/20 rounded-xl flex items-center gap-4 animate-in fade-in slide-in-from-top-2 duration-500">
                                <div className="bg-emerald-500 p-1.5 rounded-full shadow-[0_0_12px_rgba(16,185,129,0.4)]">
                                    <ShieldCheck size={14} className="text-[#030712]" />
                                </div>
                                <div>
                                    <p className="text-[10px] font-black text-emerald-500 uppercase tracking-widest mb-0.5">Secure Link Active</p>
                                    <p className="text-[9px] text-emerald-500/60 font-medium">API keys are currently encrypted and stored.</p>
                                </div>
                            </div>
                        )}

                        <div className="space-y-4">
                            <div className="space-y-2">
                                <label className="text-[10px] font-black text-slate-500 uppercase tracking-widest ml-1">API Key</label>
                                <input
                                    type="password"
                                    value={saveKeys.key}
                                    onChange={(e) => setSaveKeys({ ...saveKeys, key: e.target.value })}
                                    placeholder="••••••••••••••••"
                                    className="w-full bg-black/40 border border-white/5 rounded-xl px-4 py-3 text-sm text-white placeholder:text-slate-800 focus:outline-none focus:border-blue-500/50 focus:ring-1 focus:ring-blue-500/20 transition-all font-mono"
                                    required
                                />
                            </div>
                            <div className="space-y-2">
                                <label className="text-[10px] font-black text-slate-500 uppercase tracking-widest ml-1">Secret Key</label>
                                <input
                                    type="password"
                                    value={saveKeys.secret}
                                    onChange={(e) => setSaveKeys({ ...saveKeys, secret: e.target.value })}
                                    placeholder="••••••••••••••••"
                                    className="w-full bg-black/40 border border-white/5 rounded-xl px-4 py-3 text-sm text-white placeholder:text-slate-800 focus:outline-none focus:border-blue-500/50 focus:ring-1 focus:ring-blue-500/20 transition-all font-mono"
                                    required
                                />
                            </div>
                        </div>

                        {isExchangeInitialized && (
                            <p className="text-[9px] text-amber-500/60 font-medium text-center italic px-4">
                                ⚠️ Warning: Entering new keys will overwrite your existing configuration.
                            </p>
                        )}

                        <button
                            disabled={isSaving}
                            type="submit"
                            className="w-full py-4 bg-blue-600 hover:bg-blue-500 disabled:bg-blue-800 disabled:opacity-50 text-white rounded-xl text-xs font-black uppercase tracking-widest transition-all shadow-xl shadow-blue-900/40 flex items-center justify-center gap-3"
                        >
                            {isSaving ? (
                                <RefreshCw className="animate-spin" size={18} />
                            ) : (
                                <>
                                    <Save size={18} />
                                    {isExchangeInitialized ? 'Update Configuration' : 'Apply Configuration'}
                                </>
                            )}
                        </button>
                    </form>
                </div>
            </div>
        </div>
    );
}
