<script lang="ts">
  import type { Stats, Meta } from '../types';
  import { formatPct, formatMoney, formatRatio } from '../utils';

  export let stats: Stats;
  export let meta: Meta;

  interface StatItem {
    label: string;
    value: string;
    color?: 'green' | 'red' | 'neutral';
  }

  let items: StatItem[];
  $: items = [
    { label: '総取引数', value: String(stats.total_trades), color: 'neutral' },
    { label: '勝ち取引数', value: String(stats.winning_trades), color: 'neutral' },
    { label: '勝率', value: formatPct(stats.win_rate), color: stats.win_rate >= 0.5 ? 'green' : 'red' },
    { label: 'プロフィットファクター', value: formatRatio(stats.profit_factor), color: stats.profit_factor >= 1 ? 'green' : 'red' },
    { label: '最大DD (%)', value: formatPct(stats.max_drawdown), color: 'red' },
    { label: '最大DD ($)', value: formatMoney(stats.max_drawdown_abs), color: 'red' },
    { label: 'シャープレシオ', value: formatRatio(stats.sharpe_ratio), color: stats.sharpe_ratio >= 1 ? 'green' : 'neutral' },
    { label: 'カルマーレシオ', value: formatRatio(stats.calmar_ratio), color: stats.calmar_ratio >= 1 ? 'green' : 'neutral' },
    { label: '純利益', value: formatMoney(stats.net_profit), color: stats.net_profit >= 0 ? 'green' : 'red' },
    { label: '総利益', value: formatMoney(stats.gross_profit), color: 'green' },
    { label: '総損失', value: formatMoney(stats.gross_loss), color: 'red' },
    { label: '平均利益', value: formatMoney(stats.avg_win), color: 'green' },
    { label: '平均損失', value: formatMoney(stats.avg_loss), color: 'red' },
    { label: '平均取引', value: formatMoney(stats.avg_trade), color: stats.avg_trade >= 0 ? 'green' : 'red' },
    { label: '最大連勝', value: String(stats.max_consecutive_wins), color: 'green' },
    { label: '最大連敗', value: String(stats.max_consecutive_losses), color: 'red' },
  ];
</script>

<div class="card">
  <h2 class="card-title">パフォーマンス統計</h2>
  <div class="grid">
    {#each items as item}
      <div class="stat-item">
        <span class="stat-label">{item.label}</span>
        <span class="stat-value" class:green={item.color === 'green'} class:red={item.color === 'red'}>
          {item.value}
        </span>
      </div>
    {/each}
  </div>
</div>

<style>
  .card {
    background: #1a1a1a;
    border: 1px solid #2a2a2a;
    border-radius: 12px;
    padding: 1.5rem;
  }

  .card-title {
    font-size: 1rem;
    font-weight: 600;
    color: #00b4d8;
    margin: 0 0 1.25rem;
    text-transform: uppercase;
    letter-spacing: 0.05em;
  }

  .grid {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 0.75rem;
  }

  .stat-item {
    display: flex;
    flex-direction: column;
    gap: 0.2rem;
    padding: 0.625rem 0.75rem;
    background: #0f0f0f;
    border-radius: 8px;
    border: 1px solid #2a2a2a;
  }

  .stat-label {
    font-size: 0.7rem;
    color: #64748b;
    text-transform: uppercase;
    letter-spacing: 0.04em;
  }

  .stat-value {
    font-size: 1rem;
    font-weight: 600;
    color: #e2e8f0;
    font-variant-numeric: tabular-nums;
  }

  .stat-value.green {
    color: #22c55e;
  }

  .stat-value.red {
    color: #ef4444;
  }

  @media (max-width: 480px) {
    .grid {
      grid-template-columns: 1fr;
    }
  }
</style>
