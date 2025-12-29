export interface Opportunity {
    symbol: string;
    buy: string;
    sell: string;
    buy_price: number;
    sell_price: number;
    profit_pct: number;
    est_profit: number;
}

export interface Exchange {
    name: string;
    initialized: boolean;
    balances: Record<string, number>;
}

export interface LogEntry {
    id: string;
    msg: string;
    time: string;
    type: 'info' | 'warn' | 'success' | 'exec';
}

export interface TradeRecord {
    id: string;
    symbol: string;
    buy_ex: string;
    sell_ex: string;
    buy_price: number;
    sell_price: number;
    quantity: number;
    profit: number;
    timestamp: number;
    status: 'EXECUTING' | 'SUCCESS' | 'FAILED';
}

export interface StatusData {
    id: string;
    is_admin: boolean;
    paper_trading: boolean;
    status: string;
    stats: {
        scans: number;
        found: number;
        executed: number;
        profit: number;
    };
    exchanges: Exchange[];
    opportunities: Opportunity[];
    history: TradeRecord[];
}
