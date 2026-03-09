import type { EquityPoint } from './types';

export function formatPct(v: number): string {
  return (v * 100).toFixed(1) + '%';
}

export function formatPips(v: number): string {
  return v.toFixed(1) + ' pips';
}

export function formatMoney(v: number): string {
  return '$' + v.toLocaleString('en-US', { minimumFractionDigits: 2, maximumFractionDigits: 2 });
}

export function formatDate(ts: number): string {
  const d = new Date(ts);
  const yyyy = d.getFullYear();
  const mm = String(d.getMonth() + 1).padStart(2, '0');
  const dd = String(d.getDate()).padStart(2, '0');
  const hh = String(d.getHours()).padStart(2, '0');
  const min = String(d.getMinutes()).padStart(2, '0');
  return `${yyyy}-${mm}-${dd} ${hh}:${min}`;
}

export function formatRatio(v: number): string {
  return v.toFixed(2);
}

export function calcDrawdownSeries(equity: EquityPoint[]): { timestamp: number; drawdown: number }[] {
  let peak = -Infinity;
  return equity.map((pt) => {
    if (pt.equity > peak) peak = pt.equity;
    const dd = peak > 0 ? (pt.equity - peak) / peak : 0;
    return { timestamp: pt.timestamp, drawdown: dd };
  });
}
