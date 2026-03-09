<script lang="ts">
  import type { BacktestReport } from '../types';
  import { formatPct, formatMoney, formatRatio } from '../utils';

  export let reports: BacktestReport[];

  interface MetricDef {
    label: string;
    key: keyof import('../types').Stats;
    format: (v: number) => string;
    better: 'higher' | 'lower';
  }

  const metrics: MetricDef[] = [
    { label: '総取引数', key: 'total_trades', format: String, better: 'higher' },
    { label: '勝率', key: 'win_rate', format: formatPct, better: 'higher' },
    { label: 'PF', key: 'profit_factor', format: formatRatio, better: 'higher' },
    { label: '最大DD (%)', key: 'max_drawdown', format: formatPct, better: 'lower' },
    { label: '最大DD ($)', key: 'max_drawdown_abs', format: formatMoney, better: 'lower' },
    { label: 'シャープ', key: 'sharpe_ratio', format: formatRatio, better: 'higher' },
    { label: 'カルマー', key: 'calmar_ratio', format: formatRatio, better: 'higher' },
    { label: '純利益', key: 'net_profit', format: formatMoney, better: 'higher' },
    { label: '総利益', key: 'gross_profit', format: formatMoney, better: 'higher' },
    { label: '総損失', key: 'gross_loss', format: formatMoney, better: 'lower' },
    { label: '平均利益', key: 'avg_win', format: formatMoney, better: 'higher' },
    { label: '平均損失', key: 'avg_loss', format: formatMoney, better: 'lower' },
    { label: '平均取引', key: 'avg_trade', format: formatMoney, better: 'higher' },
  ];

  function getBestIdx(metric: MetricDef): number {
    const vals = reports.map((r) => r.stats[metric.key] as number);
    if (metric.better === 'higher') {
      return vals.indexOf(Math.max(...vals));
    } else {
      return vals.indexOf(Math.min(...vals));
    }
  }
</script>

<div class="card">
  <h2 class="card-title">比較テーブル</h2>
  <div class="table-wrap">
    <table>
      <thead>
        <tr>
          <th>指標</th>
          {#each reports as r, i}
            <th>
              <div class="run-header">
                <span class="dot" style="background:{['#00b4d8','#f97316','#22c55e','#a855f7','#ef4444'][i % 5]}"></span>
                <span class="run-id">{r.meta.symbol}</span>
              </div>
              <div class="run-sub">{r.meta.timeframe} · {r.meta.start.slice(0, 10)}</div>
            </th>
          {/each}
        </tr>
      </thead>
      <tbody>
        {#each metrics as metric}
          {@const bestIdx = getBestIdx(metric)}
          <tr>
            <td class="metric-label">{metric.label}</td>
            {#each reports as r, i}
              <td class:best={i === bestIdx}>
                {metric.format(r.stats[metric.key] as number)}
              </td>
            {/each}
          </tr>
        {/each}
      </tbody>
    </table>
  </div>
</div>

<style>
  .card {
    background: #1a1a1a;
    border: 1px solid #2a2a2a;
    border-radius: 12px;
    padding: 1.5rem;
    overflow: hidden;
  }

  .card-title {
    font-size: 1rem;
    font-weight: 600;
    color: #00b4d8;
    margin: 0 0 1.25rem;
    text-transform: uppercase;
    letter-spacing: 0.05em;
  }

  .table-wrap {
    overflow-x: auto;
  }

  table {
    width: 100%;
    border-collapse: collapse;
    font-size: 0.875rem;
  }

  thead th {
    padding: 0.75rem 1rem;
    text-align: left;
    color: #64748b;
    font-weight: 500;
    font-size: 0.75rem;
    border-bottom: 1px solid #2a2a2a;
    white-space: nowrap;
  }

  .run-header {
    display: flex;
    align-items: center;
    gap: 0.4rem;
  }

  .dot {
    width: 8px;
    height: 8px;
    border-radius: 50%;
    display: inline-block;
  }

  .run-id {
    font-weight: 600;
    color: #e2e8f0;
    font-size: 0.875rem;
  }

  .run-sub {
    font-size: 0.7rem;
    color: #64748b;
    margin-top: 0.15rem;
  }

  tbody tr {
    border-bottom: 1px solid #1e1e1e;
    transition: background 0.1s;
  }

  tbody tr:hover {
    background: rgba(255, 255, 255, 0.02);
  }

  tbody td {
    padding: 0.5rem 1rem;
    color: #94a3b8;
    font-variant-numeric: tabular-nums;
    white-space: nowrap;
  }

  .metric-label {
    color: #64748b !important;
    font-size: 0.75rem;
    text-transform: uppercase;
    letter-spacing: 0.04em;
  }

  .best {
    color: #22c55e !important;
    font-weight: 600;
  }
</style>
