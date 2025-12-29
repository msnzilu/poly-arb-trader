'use client';

import React, { createContext, useContext, useState, useEffect } from 'react';
import { useRouter, usePathname } from 'next/navigation';

interface AuthContextType {
    user: string | null;
    isAdmin: boolean;
    loading: boolean;
    login: (username: string, isAdmin: boolean) => void;
    logout: () => void;
}

const AuthContext = createContext<AuthContextType | undefined>(undefined);

export function AuthProvider({ children }: { children: React.ReactNode }) {
    const [user, setUser] = useState<string | null>(null);
    const [isAdmin, setIsAdmin] = useState(false);
    const [loading, setLoading] = useState(true);
    const router = useRouter();
    const pathname = usePathname();

    useEffect(() => {
        let isMounted = true;
        const checkAuth = async () => {
            try {
                const apiUrl = process.env.NEXT_PUBLIC_API_URL || 'http://localhost:8080';
                console.debug(`[Auth] Logic checking status at ${pathname}...`);

                const res = await fetch(`${apiUrl}/api/status`, { credentials: 'include' });

                if (res.ok) {
                    const data = await res.json();
                    if (isMounted) {
                        console.info(`[Auth] Session active for: ${data.id} (Admin: ${data.is_admin})`);
                        setUser(data.id);
                        setIsAdmin(data.is_admin || false);
                    }
                } else {
                    if (isMounted) {
                        console.warn(`[Auth] Status failed: ${res.status}. Clearing local state.`);
                        setUser(null);
                        setIsAdmin(false);
                    }
                }
            } catch (err) {
                console.error('[Auth] Connection error during check:', err);
            } finally {
                if (isMounted) setLoading(false);
            }
        };

        checkAuth();
        return () => { isMounted = false; };
    }, [pathname]);

    // Redirect logic: Prevent infinite loops with a guarded check
    useEffect(() => {
        if (loading) return;

        const isPublicPage = pathname === '/login' || pathname === '/register';

        if (!user && !isPublicPage) {
            console.warn('[Auth] Redirecting to login: Protected route.');
            router.push('/login');
        } else if (user && isPublicPage) {
            console.info('[Auth] Already authenticated, redirecting to terminal.');
            router.push('/');
        }
    }, [loading, user, pathname, router]);

    const login = (username: string, isAdmin: boolean) => {
        console.info(`[Auth] Local session established for: ${username}`);
        setUser(username);
        setIsAdmin(isAdmin);
        router.push('/');
    };

    const logout = async () => {
        console.info('[Auth] Terminating session...');
        try {
            const apiUrl = process.env.NEXT_PUBLIC_API_URL || 'http://localhost:8080';
            await fetch(`${apiUrl}/api/logout`, { method: 'POST', credentials: 'include' });
        } catch (err) {
            console.error('[Auth] Remote logout failed', err);
        }
        setUser(null);
        setIsAdmin(false);
        router.push('/login');
    };

    return (
        <AuthContext.Provider value={{ user, isAdmin, loading, login, logout }}>
            {children}
        </AuthContext.Provider>
    );
}

export function useAuth() {
    const context = useContext(AuthContext);
    if (context === undefined) {
        throw new Error('useAuth must be used within an AuthProvider');
    }
    return context;
}
