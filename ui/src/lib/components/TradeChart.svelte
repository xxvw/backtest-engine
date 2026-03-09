<script lang="ts">
  import { onMount, onDestroy } from 'svelte';
  import type { EquityPoint, TradeRecord } from '../types';
  import { formatDate, formatMoney } from '../utils';

  export let equityCurve: EquityPoint[];
  export let trades: TradeRecord[];
  export let selectedTrade: TradeRecord | null = null;

  // モード: 'all' = 全取引表示, 'single' = 選択した取引周辺にズーム
  let mode: 'all' | 'single' = 'all';

  let canvas: HTMLCanvasElement;
  let chart: import('chart.js').Chart | null = null;

  // モード切替
  $: mode = selectedTrade ? 'single' : 'all';

  // chart/data更新
  $: if (chart) {
    updateChart();
  }

  onMount(async () => {
    const {
      Chart,
      LineController,
      LineElement,
      PointElement,
      LinearScale,
      CategoryScale,
      ScatterController,
      Filler,
      Tooltip,
      Legend,
    } = await import('chart.js');

    Chart.register(
      LineController,
      ScatterController,
      LineElement,
      PointElement,
      LinearScale,
      CategoryScale,
      Filler,
      Tooltip,
      Legend,
    );

    chart = new Chart(canvas, buildConfig());
  });

  onDestroy(() => {
    chart?.destroy();
  });

  // 表示するequity_curveのスライスと対応するトレードを計算
  function getViewData(): {
    labels: string[];
    equities: number[];
    tsArray: number[];
    visibleTrades: TradeRecord[];
    focusTrade: TradeRecord | null;
  } {
    const focusTrade = selectedTrade;

    // 単一選択: エントリー前後50本ずつ表示
    if (focusTrade && mode === 'single') {
      const openIdx = equityCurve.findIndex((p) => p.timestamp >= focusTrade.open_time);
      const closeIdx = equityCurve.findIndex((p) => p.timestamp >= focusTrade.close_time);
      const start = Math.max(0, (openIdx >= 0 ? openIdx : 0) - 50);
      const end = Math.min(equityCurve.length, (closeIdx >= 0 ? closeIdx : equityCurve.length - 1) + 50);
      const slice = equityCurve.slice(start, end);
      const tsArray = slice.map((p) => p.timestamp);
      const minTs = tsArray[0] ?? 0;
      const maxTs = tsArray[tsArray.length - 1] ?? Infinity;
      return {
        labels: slice.map((p) => formatDate(p.timestamp)),
        equities: slice.map((p) => p.equity),
        tsArray,
        visibleTrades: trades.filter(
          (t) => t.open_time <= maxTs && t.close_time >= minTs,
        ),
        focusTrade,
      };
    }

    // 全体表示: データ点が多い場合は間引き（最大800点）
    const MAX_POINTS = 800;
    let slice = equityCurve;
    let step = 1;
    if (equityCurve.length > MAX_POINTS) {
      step = Math.ceil(equityCurve.length / MAX_POINTS);
      slice = equityCurve.filter((_, i) => i % step === 0);
    }
    return {
      labels: slice.map((p) => formatDate(p.timestamp)),
      equities: slice.map((p) => p.equity),
      tsArray: slice.map((p) => p.timestamp),
      visibleTrades: trades,
      focusTrade: null,
    };
  }

  // tsArrayの中で最も近いインデックスを返す
  function nearestIdx(tsArray: number[], ts: number): number {
    let best = 0;
    let bestDiff = Infinity;
    for (let i = 0; i < tsArray.length; i++) {
      const d = Math.abs(tsArray[i] - ts);
      if (d < bestDiff) {
        bestDiff = d;
        best = i;
      }
    }
    return best;
  }

  function buildDatasets(view: ReturnType<typeof getViewData>) {
    const { labels, equities, tsArray, visibleTrades, focusTrade } = view;

    // エクイティ曲線
    const equityDataset = {
      type: 'line' as const,
      label: 'Equity',
      data: equities,
      borderColor: '#00b4d8',
      borderWidth: 1.5,
      backgroundColor: 'rgba(0,180,216,0.08)',
      fill: true,
      pointRadius: 0,
      pointHoverRadius: 3,
      tension: 0.1,
      order: 10,
    };

    // エントリーマーカー（通常取引）
    const normalBuyEntry: { x: number; y: number }[] = [];
    const normalSellEntry: { x: number; y: number }[] = [];
    const normalExit: { x: number; y: number }[] = [];
    // フォーカス取引のマーカー
    const focusEntry: { x: number; y: number }[] = [];
    const focusExit: { x: number; y: number }[] = [];

    for (const t of visibleTrades) {
      const isFocus = focusTrade?.id === t.id;
      const openI = nearestIdx(tsArray, t.open_time);
      const closeI = nearestIdx(tsArray, t.close_time);
      const openEq = equities[openI];
      const closeEq = equities[closeI];

      if (isFocus) {
        focusEntry.push({ x: openI, y: openEq });
        focusExit.push({ x: closeI, y: closeEq });
      } else {
        if (t.side === 'BUY') {
          normalBuyEntry.push({ x: openI, y: openEq });
        } else {
          normalSellEntry.push({ x: openI, y: openEq });
        }
        normalExit.push({ x: closeI, y: closeEq });
      }
    }

    const markerDatasets = [
      {
        type: 'scatter' as const,
        label: 'BUY Entry',
        data: normalBuyEntry,
        pointStyle: 'triangle',
        rotation: 0,
        pointRadius: 7,
        pointHoverRadius: 9,
        backgroundColor: 'rgba(96,165,250,0.85)',
        borderColor: '#60a5fa',
        borderWidth: 1,
        order: 3,
      },
      {
        type: 'scatter' as const,
        label: 'SELL Entry',
        data: normalSellEntry,
        pointStyle: 'triangle',
        rotation: 180,
        pointRadius: 7,
        pointHoverRadius: 9,
        backgroundColor: 'rgba(248,113,113,0.85)',
        borderColor: '#f87171',
        borderWidth: 1,
        order: 3,
      },
      {
        type: 'scatter' as const,
        label: 'Exit',
        data: normalExit,
        pointStyle: 'crossRot',
        pointRadius: 6,
        pointHoverRadius: 8,
        backgroundColor: 'rgba(148,163,184,0.7)',
        borderColor: '#94a3b8',
        borderWidth: 1.5,
        order: 2,
      },
      // フォーカス取引は大きく・明るく
      {
        type: 'scatter' as const,
        label: 'Selected Entry',
        data: focusEntry,
        pointStyle: focusTrade?.side === 'BUY' ? 'triangle' : 'triangle',
        rotation: focusTrade?.side === 'BUY' ? 0 : 180,
        pointRadius: 14,
        pointHoverRadius: 16,
        backgroundColor: focusTrade?.side === 'BUY' ? 'rgba(59,130,246,1)' : 'rgba(239,68,68,1)',
        borderColor: '#ffffff',
        borderWidth: 2,
        order: 1,
      },
      {
        type: 'scatter' as const,
        label: 'Selected Exit',
        data: focusExit,
        pointStyle: 'crossRot',
        pointRadius: 14,
        pointHoverRadius: 16,
        backgroundColor: focusTrade?.pnl !== undefined && focusTrade.pnl >= 0
          ? 'rgba(34,197,94,1)'
          : 'rgba(239,68,68,1)',
        borderColor: '#ffffff',
        borderWidth: 2,
        order: 1,
      },
    ];

    return [equityDataset, ...markerDatasets];
  }

  function buildConfig() {
    const view = getViewData();
    return {
      type: 'line' as const,
      data: {
        labels: view.labels,
        datasets: buildDatasets(view) as any[],
      },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        animation: { duration: 200 },
        interaction: { mode: 'index' as const, intersect: false },
        plugins: {
          legend: {
            display: true,
            position: 'top' as const,
            labels: {
              color: '#64748b',
              usePointStyle: true,
              pointStyleWidth: 10,
              padding: 16,
              font: { size: 11 },
              filter: (item: any) =>
                !['Selected Entry', 'Selected Exit'].includes(item.text) ||
                item.text === (selectedTrade ? item.text : ''),
            },
          },
          tooltip: {
            backgroundColor: '#1a1a1a',
            borderColor: '#2a2a2a',
            borderWidth: 1,
            titleColor: '#94a3b8',
            bodyColor: '#e2e8f0',
            callbacks: {
              label: (ctx: any) => {
                if (ctx.dataset.label === 'Equity') {
                  return ` Equity: ${formatMoney(ctx.parsed.y)}`;
                }
                return ` ${ctx.dataset.label}`;
              },
            },
          },
        },
        scales: {
          x: {
            ticks: {
              color: '#64748b',
              maxTicksLimit: 10,
              maxRotation: 0,
              font: { size: 10 },
            },
            grid: { color: '#1a1a1a' },
          },
          y: {
            ticks: {
              color: '#64748b',
              callback: (v: any) => formatMoney(Number(v)),
              font: { size: 10 },
            },
            grid: { color: '#1e1e1e' },
          },
        },
      },
    };
  }

  function updateChart() {
    if (!chart) return;
    const view = getViewData();
    chart.data.labels = view.labels;
    const ds = buildDatasets(view) as any[];
    // データセット数が変わらない前提で更新
    ds.forEach((d, i) => {
      if (chart!.data.datasets[i]) {
        chart!.data.datasets[i].data = d.data;
        if (d.backgroundColor !== undefined)
          (chart!.data.datasets[i] as any).backgroundColor = d.backgroundColor;
        if (d.borderColor !== undefined)
          (chart!.data.datasets[i] as any).borderColor = d.borderColor;
      }
    });
    chart.update('none');
  }
</script>

<div class="card">
  <div class="chart-header">
    <h2 class="card-title">
      {#if mode === 'single' && selectedTrade}
        取引チャート — #{selectedTrade.id}
        <span class="trade-badge" class:buy={selectedTrade.side === 'BUY'} class:sell={selectedTrade.side === 'SELL'}>
          {selectedTrade.side}
        </span>
        <span class="trade-pnl" class:profit={selectedTrade.pnl >= 0} class:loss={selectedTrade.pnl < 0}>
          {formatMoney(selectedTrade.pnl)}
        </span>
      {:else}
        全体チャート (全取引表示)
      {/if}
    </h2>
    <div class="chart-actions">
      {#if selectedTrade}
        <button class="mode-btn active" on:click={() => {}}>取引ズーム</button>
        <button class="mode-btn" on:click={() => { /* handled via selectedTrade = null in parent */ }}>
          — 選択解除は取引一覧の行を再クリック
        </button>
      {:else}
        <span class="hint-text">取引一覧の行をクリックするとズームします</span>
      {/if}
    </div>
  </div>

  {#if selectedTrade}
    <div class="trade-info-bar">
      <div class="info-item">
        <span class="info-label">エントリー</span>
        <span class="info-value">{formatDate(selectedTrade.open_time)} @ {selectedTrade.open_price.toFixed(5)}</span>
      </div>
      <div class="info-item">
        <span class="info-label">エグジット</span>
        <span class="info-value">{formatDate(selectedTrade.close_time)} @ {selectedTrade.close_price.toFixed(5)}</span>
      </div>
      <div class="info-item">
        <span class="info-label">Pips</span>
        <span class="info-value" class:profit={selectedTrade.pips >= 0} class:loss={selectedTrade.pips < 0}>
          {selectedTrade.pips.toFixed(1)} pips
        </span>
      </div>
      <div class="info-item">
        <span class="info-label">Lot</span>
        <span class="info-value">{selectedTrade.lot.toFixed(2)}</span>
      </div>
    </div>
  {/if}

  <div class="chart-wrapper">
    <canvas bind:this={canvas}></canvas>
  </div>

  <div class="legend-note">
    <span class="legend-item"><span class="dot buy-dot">▲</span> BUY エントリー</span>
    <span class="legend-item"><span class="dot sell-dot">▼</span> SELL エントリー</span>
    <span class="legend-item"><span class="dot exit-dot">✕</span> エグジット</span>
    {#if selectedTrade}
      <span class="legend-item"><span class="dot focus-dot">★</span> 選択中取引（大マーカー）</span>
    {/if}
  </div>
</div>

<style>
  .card {
    background: #1a1a1a;
    border: 1px solid #2a2a2a;
    border-radius: 12px;
    padding: 1.5rem;
  }

  .chart-header {
    display: flex;
    align-items: center;
    justify-content: space-between;
    flex-wrap: wrap;
    gap: 0.75rem;
    margin-bottom: 0.75rem;
  }

  .card-title {
    font-size: 1rem;
    font-weight: 600;
    color: #00b4d8;
    margin: 0;
    text-transform: uppercase;
    letter-spacing: 0.05em;
    display: flex;
    align-items: center;
    gap: 0.5rem;
  }

  .trade-badge {
    font-size: 0.7rem;
    font-weight: 700;
    padding: 0.1rem 0.4rem;
    border-radius: 3px;
    text-transform: none;
    letter-spacing: 0;
  }

  .trade-badge.buy {
    background: rgba(59,130,246,0.2);
    color: #60a5fa;
    border: 1px solid rgba(59,130,246,0.4);
  }

  .trade-badge.sell {
    background: rgba(239,68,68,0.2);
    color: #f87171;
    border: 1px solid rgba(239,68,68,0.4);
  }

  .trade-pnl {
    font-size: 0.85rem;
    text-transform: none;
    letter-spacing: 0;
    font-variant-numeric: tabular-nums;
  }

  .profit { color: #22c55e; }
  .loss   { color: #ef4444; }

  .chart-actions {
    display: flex;
    align-items: center;
    gap: 0.5rem;
  }

  .mode-btn {
    padding: 0.25rem 0.65rem;
    border: 1px solid #2a2a2a;
    border-radius: 5px;
    background: #0f0f0f;
    color: #64748b;
    font-size: 0.75rem;
    cursor: pointer;
    transition: all 0.15s;
  }

  .mode-btn.active {
    border-color: #00b4d8;
    color: #00b4d8;
    background: rgba(0,180,216,0.1);
  }

  .hint-text {
    font-size: 0.75rem;
    color: #475569;
  }

  .trade-info-bar {
    display: flex;
    gap: 1.5rem;
    flex-wrap: wrap;
    background: #0f0f0f;
    border: 1px solid #2a2a2a;
    border-radius: 8px;
    padding: 0.6rem 1rem;
    margin-bottom: 0.75rem;
  }

  .info-item {
    display: flex;
    flex-direction: column;
    gap: 0.1rem;
  }

  .info-label {
    font-size: 0.65rem;
    color: #475569;
    text-transform: uppercase;
    letter-spacing: 0.05em;
  }

  .info-value {
    font-size: 0.85rem;
    font-weight: 600;
    color: #e2e8f0;
    font-variant-numeric: tabular-nums;
  }

  .chart-wrapper {
    position: relative;
    height: 380px;
  }

  .legend-note {
    display: flex;
    gap: 1.25rem;
    flex-wrap: wrap;
    margin-top: 0.75rem;
    padding-top: 0.75rem;
    border-top: 1px solid #1e1e1e;
  }

  .legend-item {
    display: flex;
    align-items: center;
    gap: 0.3rem;
    font-size: 0.72rem;
    color: #475569;
  }

  .dot {
    font-size: 0.8rem;
  }

  .buy-dot  { color: #60a5fa; }
  .sell-dot { color: #f87171; }
  .exit-dot { color: #94a3b8; }
  .focus-dot { color: #fbbf24; }
</style>
