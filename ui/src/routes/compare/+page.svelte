<script lang="ts">
  import { onMount, onDestroy } from 'svelte';
  import FileUpload from '$lib/components/FileUpload.svelte';
  import CompareView from '$lib/components/CompareView.svelte';
  import type { BacktestReport } from '$lib/types';
  import { formatDate } from '$lib/utils';

  const MAX_REPORTS = 5;
  const PALETTE = ['#00b4d8', '#f97316', '#22c55e', '#a855f7', '#ef4444'];

  let reports: BacktestReport[] = [];
  let canvas: HTMLCanvasElement;
  let chart: import('chart.js').Chart | null = null;
  let chartMounted = false;

  function handleLoad(e: CustomEvent<BacktestReport[]>) {
    const incoming = e.detail;
    const combined = [...reports, ...incoming].slice(0, MAX_REPORTS);
    reports = combined;
  }

  function removeReport(i: number) {
    reports = reports.filter((_, idx) => idx !== i);
  }

  $: if (chartMounted && reports.length > 0) {
    renderOverlayChart();
  }

  $: if (chartMounted && reports.length === 0 && chart) {
    chart.destroy();
    chart = null;
  }

  onMount(() => {
    chartMounted = true;
  });

  onDestroy(() => {
    chart?.destroy();
  });

  async function renderOverlayChart() {
    const {
      Chart,
      LineController,
      LineElement,
      PointElement,
      LinearScale,
      CategoryScale,
      Filler,
      Tooltip,
      Legend,
    } = await import('chart.js');

    Chart.register(LineController, LineElement, PointElement, LinearScale, CategoryScale, Filler, Tooltip, Legend);

    if (chart) {
      chart.destroy();
      chart = null;
    }

    if (!canvas) return;

    const datasets = reports.map((r, i) => ({
      label: `${r.meta.symbol} (${r.meta.timeframe})`,
      data: r.equity_curve.map((p) => ({ x: formatDate(p.timestamp), y: p.equity })),
      borderColor: PALETTE[i % PALETTE.length],
      borderWidth: 2,
      backgroundColor: 'transparent',
      pointRadius: r.equity_curve.length > 500 ? 0 : 2,
      tension: 0.3,
      fill: false,
    }));

    chart = new Chart(canvas, {
      type: 'line',
      data: { datasets },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        animation: { duration: 300 },
        interaction: { mode: 'index', intersect: false },
        plugins: {
          legend: {
            display: true,
            labels: { color: '#94a3b8', boxWidth: 12, padding: 16 },
          },
          tooltip: {
            backgroundColor: '#1a1a1a',
            borderColor: '#2a2a2a',
            borderWidth: 1,
            titleColor: '#94a3b8',
            bodyColor: '#e2e8f0',
          },
        },
        scales: {
          x: {
            ticks: { color: '#64748b', maxTicksLimit: 8, maxRotation: 0 },
            grid: { color: '#1e1e1e' },
          },
          y: {
            ticks: { color: '#64748b' },
            grid: { color: '#1e1e1e' },
          },
        },
      },
    });
  }
</script>

<svelte:head>
  <title>Compare Results – Forex Backtest</title>
</svelte:head>

<div class="app">
  <header class="header">
    <div class="header-inner">
      <div class="brand">
        <span class="brand-icon">◈</span>
        <h1 class="brand-title">Compare Results</h1>
      </div>
      <nav>
        <a href="/" class="nav-link">← Dashboard</a>
      </nav>
    </div>
  </header>

  <main class="main">
    <section class="upload-section">
      <div class="upload-header">
        <p class="upload-hint">
          最大{MAX_REPORTS}件のJSONレポートをロードして比較します（現在: {reports.length}件）
        </p>
        {#if reports.length > 0}
          <div class="loaded-chips">
            {#each reports as r, i}
              <span class="chip" style="border-color:{PALETTE[i % PALETTE.length]}">
                <span class="chip-dot" style="background:{PALETTE[i % PALETTE.length]}"></span>
                {r.meta.symbol} {r.meta.timeframe}
                <button class="chip-remove" on:click={() => removeReport(i)}>×</button>
              </span>
            {/each}
          </div>
        {/if}
      </div>
      {#if reports.length < MAX_REPORTS}
        <FileUpload multiple on:load={handleLoad} />
      {:else}
        <p class="limit-msg">最大件数に達しました（{MAX_REPORTS}件）</p>
      {/if}
    </section>

    {#if reports.length > 0}
      <div class="content">
        <div class="card overlay-card">
          <h2 class="card-title">資産曲線 比較</h2>
          <div class="chart-wrapper">
            <canvas bind:this={canvas}></canvas>
          </div>
        </div>

        <CompareView {reports} />
      </div>
    {/if}
  </main>
</div>

<style>
  .app {
    min-height: 100vh;
    background: #0f0f0f;
  }

  .header {
    background: #1a1a1a;
    border-bottom: 1px solid #2a2a2a;
    position: sticky;
    top: 0;
    z-index: 10;
  }

  .header-inner {
    max-width: 1400px;
    margin: 0 auto;
    padding: 0.875rem 1.5rem;
    display: flex;
    align-items: center;
    justify-content: space-between;
  }

  .brand {
    display: flex;
    align-items: center;
    gap: 0.75rem;
  }

  .brand-icon {
    color: #00b4d8;
    font-size: 1.5rem;
  }

  .brand-title {
    font-size: 1.1rem;
    font-weight: 700;
    color: #e2e8f0;
    margin: 0;
  }

  .nav-link {
    color: #00b4d8;
    text-decoration: none;
    font-size: 0.875rem;
    font-weight: 500;
    padding: 0.4rem 0.75rem;
    border: 1px solid rgba(0, 180, 216, 0.3);
    border-radius: 6px;
    transition: all 0.15s;
  }

  .nav-link:hover {
    background: rgba(0, 180, 216, 0.1);
    border-color: #00b4d8;
  }

  .main {
    max-width: 1400px;
    margin: 0 auto;
    padding: 2rem 1.5rem;
    display: flex;
    flex-direction: column;
    gap: 2rem;
  }

  .upload-section {
    max-width: 700px;
    margin: 0 auto;
    width: 100%;
  }

  .upload-header {
    margin-bottom: 1rem;
    text-align: center;
  }

  .upload-hint {
    color: #64748b;
    font-size: 0.9rem;
    margin: 0 0 0.75rem;
  }

  .loaded-chips {
    display: flex;
    flex-wrap: wrap;
    gap: 0.5rem;
    justify-content: center;
    margin-bottom: 0.75rem;
  }

  .chip {
    display: flex;
    align-items: center;
    gap: 0.35rem;
    padding: 0.25rem 0.6rem;
    border: 1px solid;
    border-radius: 20px;
    font-size: 0.8rem;
    color: #e2e8f0;
    background: rgba(255, 255, 255, 0.03);
  }

  .chip-dot {
    width: 8px;
    height: 8px;
    border-radius: 50%;
  }

  .chip-remove {
    background: none;
    border: none;
    color: #64748b;
    cursor: pointer;
    padding: 0;
    font-size: 0.9rem;
    line-height: 1;
    transition: color 0.15s;
  }

  .chip-remove:hover {
    color: #ef4444;
  }

  .limit-msg {
    text-align: center;
    color: #f97316;
    font-size: 0.875rem;
    padding: 1rem;
    border: 1px dashed #2a2a2a;
    border-radius: 8px;
  }

  .content {
    display: flex;
    flex-direction: column;
    gap: 1.5rem;
  }

  .card {
    background: #1a1a1a;
    border: 1px solid #2a2a2a;
    border-radius: 12px;
    padding: 1.5rem;
  }

  .overlay-card .card-title {
    font-size: 1rem;
    font-weight: 600;
    color: #00b4d8;
    margin: 0 0 1.25rem;
    text-transform: uppercase;
    letter-spacing: 0.05em;
  }

  .chart-wrapper {
    position: relative;
    height: 360px;
  }

  @media (max-width: 768px) {
    .main {
      padding: 1rem;
    }
  }
</style>
