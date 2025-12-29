'use client';

import { useState } from 'react';
import { useRouter } from 'next/navigation';
import Link from 'next/link';
import {
    ShieldCheck,
    Key,
    User,
    ArrowRight,
    Layers,
    RefreshCw,
    AlertCircle,
    CheckCircle2
} from 'lucide-react';

export default function RegisterPage() {
    const [username, setUsername] = useState('');
    const [password, setPassword] = useState('');
    const [confirmPassword, setConfirmPassword] = useState('');
    const [error, setError] = useState<string | null>(null);
    const [success, setSuccess] = useState(false);
    const [loading, setLoading] = useState(false);
    const router = useRouter();

    const handleRegister = async (e: React.FormEvent) => {
        e.preventDefault();
        setLoading(true);
        setError(null);

        if (password !== confirmPassword) {
            setError('Passwords do not match');
            setLoading(false);
            return;
        }

        try {
            const apiUrl = process.env.NEXT_PUBLIC_API_URL || 'http://localhost:8080';
            const formData = new URLSearchParams();
            formData.append('user', username);
            formData.append('pass', password);

            const response = await fetch(`${apiUrl}/api/register`, {
                method: 'POST',
                headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
                body: formData.toString(),
                credentials: 'include'
            });

            if (response.ok) {
                setSuccess(true);
                setTimeout(() => router.push('/login'), 2000);
            } else {
                const data = await response.json();
                setError(data.error === 'user_exists' ? 'Username already taken' : 'Registration failed');
            }
        } catch (err) {
            setError('Backend connection error');
        } finally {
            setLoading(false);
        }
    };

    return (
        <main className="min-h-screen flex items-center justify-center p-4 relative overflow-hidden bg-[#030712]">
            {/* Background Blobs */}
            <div className="absolute top-[20%] right-[10%] w-[35%] h-[35%] bg-blue-600/10 rounded-full blur-[120px] animate-pulse"></div>
            <div className="absolute bottom-[20%] left-[10%] w-[35%] h-[35%] bg-blue-800/10 rounded-full blur-[120px] animate-pulse delay-700"></div>

            <div className="w-full max-w-[440px] z-10">
                {/* Logo */}
                <div className="flex flex-col items-center mb-10 animate-in fade-in duration-700">
                    <div className="p-3 bg-blue-600 rounded-2xl shadow-2xl shadow-blue-600/20 mb-4">
                        <Layers className="text-white" size={32} />
                    </div>
                    <h1 className="text-3xl font-black tracking-tighter text-white uppercase italic">
                        ArbBot<span className="text-blue-500">Terminal</span>
                    </h1>
                    <p className="text-[10px] font-black text-slate-500 uppercase tracking-[0.4em] mt-2">
                        Operator Registration
                    </p>
                </div>

                <div className="glass-card p-8 sm:p-10 border-white/5 shadow-2xl animate-in slide-in-from-top-4 duration-500">
                    {success ? (
                        <div className="text-center py-10 animate-in zoom-in-95 duration-500">
                            <div className="w-16 h-16 bg-emerald-500/20 rounded-full flex items-center justify-center mx-auto mb-6">
                                <CheckCircle2 className="text-emerald-500" size={32} />
                            </div>
                            <h2 className="text-xl font-bold text-white uppercase italic mb-2 tracking-tight">Identity <span className="text-emerald-500">Verified</span></h2>
                            <p className="text-xs font-medium text-slate-500 mb-8">Access granted. Redirecting to login portal...</p>
                            <div className="w-full h-1 bg-white/5 rounded-full overflow-hidden">
                                <div className="h-full bg-emerald-500 animate-progress"></div>
                            </div>
                        </div>
                    ) : (
                        <>
                            <div className="mb-8">
                                <h2 className="text-xl font-bold text-white tracking-tight italic uppercase">New <span className="text-blue-500">Protocol</span></h2>
                                <p className="text-xs font-medium text-slate-500 mt-1">Create unique terminal credentials.</p>
                            </div>

                            <form onSubmit={handleRegister} className="space-y-5">
                                <div className="space-y-1.5">
                                    <label className="text-[9px] font-black uppercase tracking-widest text-slate-500 ml-1">Terminal ID</label>
                                    <div className="relative group">
                                        <User className="absolute left-4 top-1/2 -translate-y-1/2 text-slate-600 group-focus-within:text-blue-500 transition-colors" size={16} />
                                        <input
                                            autoFocus
                                            type="text"
                                            value={username}
                                            onChange={(e) => setUsername(e.target.value)}
                                            placeholder="Username"
                                            className="w-full bg-white/[0.03] border border-white/5 rounded-xl pl-12 pr-4 py-4 text-sm font-mono text-white focus:outline-none focus:border-blue-500/40 transition-all placeholder:text-slate-700"
                                            required
                                        />
                                    </div>
                                </div>

                                <div className="space-y-1.5">
                                    <label className="text-[9px] font-black uppercase tracking-widest text-slate-500 ml-1">Master Access Key</label>
                                    <div className="relative group">
                                        <Key className="absolute left-4 top-1/2 -translate-y-1/2 text-slate-600 group-focus-within:text-blue-500 transition-colors" size={16} />
                                        <input
                                            type="password"
                                            value={password}
                                            onChange={(e) => setPassword(e.target.value)}
                                            placeholder="••••••••••••"
                                            className="w-full bg-white/[0.03] border border-white/5 rounded-xl pl-12 pr-4 py-4 text-sm font-mono text-white focus:outline-none focus:border-blue-500/40 transition-all placeholder:text-slate-700"
                                            required
                                        />
                                    </div>
                                </div>

                                <div className="space-y-1.5">
                                    <label className="text-[9px] font-black uppercase tracking-widest text-slate-500 ml-1">Re-verify Key</label>
                                    <div className="relative group">
                                        <ShieldCheck className="absolute left-4 top-1/2 -translate-y-1/2 text-slate-600 group-focus-within:text-blue-500 transition-colors" size={16} />
                                        <input
                                            type="password"
                                            value={confirmPassword}
                                            onChange={(e) => setConfirmPassword(e.target.value)}
                                            placeholder="••••••••••••"
                                            className="w-full bg-white/[0.03] border border-white/5 rounded-xl pl-12 pr-4 py-4 text-sm font-mono text-white focus:outline-none focus:border-blue-500/40 transition-all placeholder:text-slate-700"
                                            required
                                        />
                                    </div>
                                </div>

                                {error && (
                                    <div className="flex items-center gap-2 p-3 bg-red-500/10 border border-red-500/20 rounded-xl">
                                        <AlertCircle size={14} className="text-red-500 shrink-0" />
                                        <p className="text-[10px] font-bold text-red-500 uppercase tracking-tight">{error}</p>
                                    </div>
                                )}

                                <button
                                    disabled={loading}
                                    className="w-full py-4 bg-blue-600 hover:bg-blue-500 disabled:bg-blue-800 disabled:opacity-50 text-white rounded-xl text-xs font-black uppercase tracking-widest transition-all shadow-xl shadow-blue-900/40 flex items-center justify-center gap-3 group mt-4"
                                >
                                    {loading ? (
                                        <RefreshCw className="animate-spin" size={18} />
                                    ) : (
                                        <>
                                            Register Operator
                                            <ArrowRight size={18} className="group-hover:translate-x-1 transition-transform" />
                                        </>
                                    )}
                                </button>
                            </form>

                            <div className="mt-8 pt-8 border-t border-white/5 text-center">
                                <p className="text-[10px] font-bold text-slate-600 uppercase tracking-widest">
                                    Existing ID?
                                    <Link href="/login" className="text-blue-500 ml-2 hover:text-blue-400 transition-colors underline underline-offset-4 px-2">
                                        Terminal Login
                                    </Link>
                                </p>
                            </div>
                        </>
                    )}
                </div>
            </div>
        </main>
    );
}
