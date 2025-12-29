'use client';

import { useState, useEffect } from 'react';
import { useRouter } from 'next/navigation';
import {
    Users,
    UserMinus,
    Shield,
    ChevronLeft,
    Clock,
    Activity,
    Layers,
    Search,
    AlertCircle,
    RefreshCw,
    MoreVertical,
    Terminal,
    FileText,
    Activity as ActivityIcon
} from 'lucide-react';
import { useAuth } from '../context/AuthContext';

interface UserEntry {
    username: string;
    is_admin: boolean;
    created_at: string;
}

export default function AdminPage() {
    const { user, isAdmin, loading: authLoading } = useAuth();
    const router = useRouter();
    const [users, setUsers] = useState<UserEntry[]>([]);
    const [loading, setLoading] = useState(true);
    const [error, setError] = useState<string | null>(null);
    const [searchTerm, setSearchTerm] = useState('');
    const [deleting, setDeleting] = useState<string | null>(null);

    const fetchUsers = async () => {
        try {
            const apiUrl = process.env.NEXT_PUBLIC_API_URL || 'http://localhost:8080';
            const res = await fetch(`${apiUrl}/api/admin/users`, { credentials: 'include' });
            if (res.status === 403) {
                router.push('/');
                return;
            }
            if (!res.ok) throw new Error('Failed to fetch operators');
            const data = await res.json();
            setUsers(data.users || []);
        } catch (err: any) {
            setError(err.message);
        } finally {
            setLoading(false);
        }
    };

    useEffect(() => {
        if (!authLoading) {
            if (!isAdmin) {
                router.push('/');
            } else {
                fetchUsers();
            }
        }
    }, [authLoading, isAdmin, router]);

    const handleDeleteUser = async (targetUser: string) => {
        if (!confirm(`Are you sure you want to terminate access for operator: ${targetUser}?`)) return;

        setDeleting(targetUser);
        try {
            const apiUrl = process.env.NEXT_PUBLIC_API_URL || 'http://localhost:8080';
            const formData = new URLSearchParams();
            formData.append('user', targetUser);

            const res = await fetch(`${apiUrl}/api/admin/delete_user`, {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/x-www-form-urlencoded',
                },
                credentials: 'include',
                body: formData.toString(),
            });

            if (res.ok) {
                setUsers(users.filter(u => u.username !== targetUser));
            } else {
                const data = await res.json();
                alert(data.error || 'Failed to delete user');
            }
        } catch (err) {
            alert('Connection error');
        } finally {
            setDeleting(null);
        }
    };

    const filteredUsers = users.filter(u =>
        u.username.toLowerCase().includes(searchTerm.toLowerCase())
    );

    if (authLoading || loading) {
        return (
            <div className="flex items-center justify-center min-h-screen bg-[#030712]">
                <div className="flex flex-col items-center gap-4">
                    <RefreshCw className="animate-spin text-blue-500" size={32} />
                    <p className="text-[10px] font-black text-slate-500 uppercase tracking-widest text-center animate-pulse">
                        Establishing Encrypted <br /> Admin Tunnel
                    </p>
                </div>
            </div>
        );
    }

    return (
        <main className="container mx-auto px-4 py-8 max-w-5xl relative">
            <div className="blob -top-20 -right-20 bg-blue-600/10"></div>

            {/* Header */}
            <div className="flex flex-col sm:flex-row justify-between items-start sm:items-center gap-6 mb-10">
                <div>
                    <button
                        onClick={() => router.push('/')}
                        className="flex items-center gap-2 text-[10px] font-black text-slate-500 uppercase tracking-widest hover:text-blue-500 transition-colors mb-4 group"
                    >
                        <ChevronLeft size={14} className="group-hover:-translate-x-1 transition-transform" />
                        Back to Terminal
                    </button>
                    <div className="flex items-center gap-4">
                        <div className="p-3 bg-blue-600/10 rounded-2xl border border-blue-500/20">
                            <Users className="text-blue-500" size={24} />
                        </div>
                        <div>
                            <h1 className="text-2xl font-black tracking-tighter text-white uppercase italic">
                                Operator <span className="text-blue-500">Management</span>
                            </h1>
                            <p className="text-[10px] font-black text-slate-500 uppercase tracking-[0.2em] mt-1">
                                Authorized Admin Session // ID: {user}
                            </p>
                        </div>
                    </div>
                </div>

                <div className="flex items-center gap-3">
                    <div className="bg-emerald-500/10 border border-emerald-500/20 px-3 py-1.5 rounded-full flex items-center gap-2">
                        <Activity size={12} className="text-emerald-500" />
                        <span className="text-[9px] font-black text-emerald-500 uppercase tracking-widest">Database Linked</span>
                    </div>
                </div>
            </div>

            {/* Grid Layout */}
            <div className="grid grid-cols-1 gap-8">
                {/* Controls */}
                <div className="flex flex-col sm:flex-row gap-4 items-center justify-between">
                    <div className="relative w-full sm:w-80 group">
                        <Search className="absolute left-4 top-1/2 -translate-y-1/2 text-slate-600 group-focus-within:text-blue-500 transition-colors" size={16} />
                        <input
                            type="text"
                            placeholder="Search Operators..."
                            value={searchTerm}
                            onChange={(e) => setSearchTerm(e.target.value)}
                            className="w-full bg-white/[0.03] border border-white/5 rounded-xl pl-12 pr-4 py-3 text-xs font-mono text-white focus:outline-none focus:border-blue-500/30 transition-all placeholder:text-slate-700"
                        />
                    </div>
                    <div className="text-[10px] font-black text-slate-600 uppercase tracking-widest">
                        Showing {filteredUsers.length} total units
                    </div>
                </div>

                {/* User Table & Audit Log Tabs */}
                <div className="space-y-6">
                    <div className="flex items-center gap-6 border-b border-white/5 px-1">
                        <button className="pb-4 text-[10px] font-black text-blue-500 uppercase tracking-[0.3em] border-b-2 border-blue-500">
                            Active Operators
                        </button>
                        <button className="pb-4 text-[10px] font-black text-slate-600 uppercase tracking-[0.3em] hover:text-slate-400 transition-colors">
                            System Audit Log
                        </button>
                        <button className="pb-4 text-[10px] font-black text-slate-600 uppercase tracking-[0.3em] hover:text-slate-400 transition-colors">
                            Global Constraints
                        </button>
                    </div>

                    <div className="glass-card overflow-hidden border-white/5 shadow-2xl">
                        <table className="w-full text-left border-collapse">
                            <thead>
                                <tr className="border-b border-white/5 bg-white/[0.01]">
                                    <th className="px-6 py-4 text-[9px] font-black text-slate-500 uppercase tracking-widest">Operator Identity</th>
                                    <th className="px-6 py-4 text-[9px] font-black text-slate-500 uppercase tracking-widest">Access Level</th>
                                    <th className="px-6 py-4 text-[9px] font-black text-slate-500 uppercase tracking-widest">Initialization</th>
                                    <th className="px-6 py-4 text-[9px] font-black text-slate-500 uppercase tracking-widest text-right">Actions</th>
                                </tr>
                            </thead>
                            <tbody className="divide-y divide-white/5">
                                {filteredUsers.map((u, i) => (
                                    <tr key={u.username} className="hover:bg-white/[0.02] transition-colors group">
                                        <td className="px-6 py-5">
                                            <div className="flex items-center gap-3">
                                                <div className="w-8 h-8 rounded-lg bg-blue-500/10 flex items-center justify-center border border-blue-500/20">
                                                    <Layers size={14} className="text-blue-500" />
                                                </div>
                                                <div>
                                                    <p className="text-sm font-black text-white">{u.username}</p>
                                                    <p className="text-[9px] font-mono text-slate-600 lowercase tracking-tighter">operator_node://{u.username.replace(/\s+/g, '_')}</p>
                                                </div>
                                            </div>
                                        </td>
                                        <td className="px-6 py-5">
                                            {u.is_admin ? (
                                                <div className="inline-flex items-center gap-1.5 px-2 py-1 bg-indigo-500/10 border border-indigo-500/20 rounded-md">
                                                    <Shield size={10} className="text-indigo-500" />
                                                    <span className="text-[8px] font-black text-indigo-500 uppercase">SuperUser</span>
                                                </div>
                                            ) : (
                                                <div className="inline-flex items-center gap-1.5 px-2 py-1 bg-slate-500/10 border border-slate-500/20 rounded-md">
                                                    <Activity size={10} className="text-slate-500" />
                                                    <span className="text-[8px] font-black text-slate-500 uppercase">Standard</span>
                                                </div>
                                            )}
                                        </td>
                                        <td className="px-6 py-5">
                                            <div className="flex items-center gap-2 text-slate-500">
                                                <Clock size={12} />
                                                <span className="text-[10px] font-mono">{u.created_at}</span>
                                            </div>
                                        </td>
                                        <td className="px-6 py-5 text-right">
                                            {u.username !== user ? (
                                                <button
                                                    onClick={() => handleDeleteUser(u.username)}
                                                    disabled={deleting === u.username}
                                                    className="p-2 hover:bg-red-500/10 rounded-lg text-slate-600 hover:text-red-500 border border-transparent hover:border-red-500/20 transition-all"
                                                    title="Terminate Operator Access"
                                                >
                                                    {deleting === u.username ? <RefreshCw size={14} className="animate-spin" /> : <UserMinus size={14} />}
                                                </button>
                                            ) : (
                                                <div className="text-[8px] font-black text-slate-700 uppercase italic px-2">Current Session</div>
                                            )}
                                        </td>
                                    </tr>
                                ))}
                                {filteredUsers.length === 0 && (
                                    <tr>
                                        <td colSpan={4} className="px-6 py-20 text-center">
                                            <div className="flex flex-col items-center gap-3">
                                                <AlertCircle className="text-slate-800" size={32} />
                                                <p className="text-xs font-mono text-slate-600 uppercase tracking-widest">No matching operators found</p>
                                            </div>
                                        </td>
                                    </tr>
                                )}
                            </tbody>
                        </table>
                    </div>
                </div>

                {/* Security Info & Placeholder Audit Feed */}
                <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
                    <div className="lg:col-span-2 space-y-4">
                        <div className="flex items-center justify-between px-1">
                            <h3 className="text-[9px] font-black text-slate-500 uppercase tracking-widest">Recent System Events</h3>
                            <ActivityIcon size={12} className="text-slate-700" />
                        </div>
                        <div className="glass-card p-4 space-y-3 bg-white/[0.01]">
                            <div className="flex items-center justify-between text-[10px] border-b border-white/5 pb-2">
                                <div className="flex items-center gap-2">
                                    <Terminal size={10} className="text-blue-500" />
                                    <span className="text-slate-300 font-mono">auth_node://register_success</span>
                                </div>
                                <span className="text-slate-600 font-mono">2 min ago</span>
                            </div>
                            <div className="flex items-center justify-between text-[10px] border-b border-white/5 pb-2">
                                <div className="flex items-center gap-2">
                                    <FileText size={10} className="text-emerald-500" />
                                    <span className="text-slate-300 font-mono">config_node://update_api_keys</span>
                                </div>
                                <span className="text-slate-600 font-mono">15 min ago</span>
                            </div>
                            <div className="flex items-center justify-between text-[10px]">
                                <div className="flex items-center gap-2">
                                    <Shield size={10} className="text-indigo-500" />
                                    <span className="text-slate-300 font-mono">security_node://elevated_session</span>
                                </div>
                                <span className="text-slate-600 font-mono">1 hour ago</span>
                            </div>
                        </div>
                    </div>

                    <div className="p-6 bg-amber-500/5 border border-amber-500/10 rounded-2xl flex flex-col gap-4">
                        <div className="flex items-center gap-2">
                            <AlertCircle className="text-amber-500" size={18} />
                            <h4 className="text-[10px] font-black text-amber-500 uppercase tracking-widest">Administrative Protocol</h4>
                        </div>
                        <p className="text-[10px] font-medium text-slate-400 leading-relaxed uppercase">
                            Terminating operator access is immediate and irreversible. All associated exchange configurations
                            for the targeting ID will be purged from the transient memory upon next system reload.
                        </p>
                    </div>
                </div>
            </div>
        </main>
    );
}
