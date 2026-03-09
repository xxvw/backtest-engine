export interface TradeRecord {
  id: number;
  symbol: string;
  side: 'BUY' | 'SELL';
  lot: number;
  open_price: number;
  close_price: number;
  pnl: number;
  pips: number;
  open_time: number;  // unix ms
  close_time: number; // unix ms
}

export interface EquityPoint {
  timestamp: number; // unix ms
  equity: number;
}

export interface Stats {
  total_trades: number;
  winning_trades: number;
  win_rate: number;
  profit_factor: number;
  max_drawdown: number;
  max_drawdown_abs: number;
  sharpe_ratio: number;
  calmar_ratio: number;
  net_profit: number;
  gross_profit: number;
  gross_loss: number;
  avg_win: number;
  avg_loss: number;
  avg_trade: number;
  max_consecutive_wins: number;
  max_consecutive_losses: number;
}

export interface WalkForwardPeriod {
  period: number;
  train_start: string;
  train_end: string;
  test_start: string;
  test_end: string;
  test_net_profit: number;
  test_win_rate: number;
  test_profit_factor: number;
  test_max_drawdown: number;
}

export interface Meta {
  symbol: string;
  timeframe: string;
  start: string;
  end: string;
  initial_balance: number;
}

export interface BacktestReport {
  run_id: string;
  meta: Meta;
  stats: Stats;
  equity_curve: EquityPoint[];
  trades: TradeRecord[];
  walk_forward: WalkForwardPeriod[];
}
