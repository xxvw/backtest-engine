<script lang="ts">
  import FileUpload from '$lib/components/FileUpload.svelte';
  import StatsCard from '$lib/components/StatsCard.svelte';
  import EquityChart from '$lib/components/EquityChart.svelte';
  import DrawdownChart from '$lib/components/DrawdownChart.svelte';
  import WalkForwardChart from '$lib/components/WalkForwardChart.svelte';
  import TradeTable from '$lib/components/TradeTable.svelte';
  import TradeChart from '$lib/components/TradeChart.svelte';
  import type { BacktestReport, TradeRecord } from '$lib/types';
  import { formatMoney } from '$lib/utils';

  let report: BacktestReport | null = null;
  let selectedTrade: TradeRecord | null = null;

  function handleLoad(e: CustomEvent<BacktestReport>) {
    report = e.detail;
    selectedTrade = null;
  }

  function handleTradeSelect(e: CustomEvent<TradeRecord | null>) {
    selectedTrade = e.detail;
    // 取引を選択したらTradeChartセクションまでスクロール
    if (e.detail) {
      setTimeout(() => {
        document.getElementById('trade-chart-section')?.scrollIntoView({ behavior: 'smooth', block: 'start' });
      }, 50);
    }
  }
</script>

<svelte:head>
  <title>Forex Backtest Dashboard</title>
</svelte:head>

<div class="app">
  <header class="header">
    <div class="header-inner">
      <div class="brand">
        <span class="brand-icon">◈</span>
        <h1 class="brand-title">Forex Backtest Dashboard</h1>
      </div>
      <nav>
        <a href="/compare" class="nav-link">Compare →</a>
      </nav>
    </div>
  </header>

  <main class="main">
    {#if !report}
      <div class="upload-section">
        <p class="upload-hint">バックテストJSONレポートをロードして結果を可視化します</p>
        <FileUpload on:load={handleLoad} />
      </div>
    {:else}
      <div class="meta-banner">
        <div class="meta-item">
          <span class="meta-label">Symbol</span>
          <span class="meta-value accent">{report.meta.symbol}</span>
        </div>
        <div class="meta-item">
          <span class="meta-label">Timeframe</span>
          <span class="meta-value">{report.meta.timeframe}</span>
        </div>
        <div class="meta-item">
          <span class="meta-label">期間</span>
          <span class="meta-value">{report.meta.start} → {report.meta.end}</span>
        </div>
        <div class="meta-item">
          <span class="meta-label">初期残高</span>
          <span class="meta-value accent">{formatMoney(report.meta.initial_balance)}</span>
        </div>
        <button class="reset-btn" on:click={() => (report = null)}>× リセット</button>
      </div>

      <div class="content">
        <section class="section">
          <StatsCard stats={report.stats} meta={report.meta} />
        </section>

        <section class="section charts-grid">
          <EquityChart equityCurve={report.equity_curve} />
          <DrawdownChart equityCurve={report.equity_curve} />
        </section>

        <section class="section" id="trade-chart-section">
          <TradeChart
            equityCurve={report.equity_curve}
            trades={report.trades}
            selectedTrade={selectedTrade}
          />
        </section>

        {#if report.walk_forward && report.walk_forward.length > 0}
          <section class="section">
            <WalkForwardChart periods={report.walk_forward} />
          </section>
        {/if}

        <section class="section">
          <TradeTable
            trades={report.trades}
            selectedTradeId={selectedTrade?.id ?? null}
            on:select={handleTradeSelect}
          />
        </section>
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
    letter-spacing: 0.02em;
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
  }

  .upload-section {
    max-width: 600px;
    margin: 4rem auto;
    text-align: center;
  }

  .upload-hint {
    color: #64748b;
    margin-bottom: 1.5rem;
    font-size: 0.95rem;
  }

  .meta-banner {
    display: flex;
    align-items: center;
    gap: 1.5rem;
    flex-wrap: wrap;
    background: #1a1a1a;
    border: 1px solid #2a2a2a;
    border-radius: 10px;
    padding: 0.875rem 1.25rem;
    margin-bottom: 1.5rem;
  }

  .meta-item {
    display: flex;
    flex-direction: column;
    gap: 0.1rem;
  }

  .meta-label {
    font-size: 0.65rem;
    color: #64748b;
    text-transform: uppercase;
    letter-spacing: 0.06em;
  }

  .meta-value {
    font-size: 0.9rem;
    font-weight: 600;
    color: #e2e8f0;
  }

  .meta-value.accent {
    color: #00b4d8;
  }

  .reset-btn {
    margin-left: auto;
    padding: 0.3rem 0.7rem;
    border: 1px solid #2a2a2a;
    border-radius: 6px;
    background: transparent;
    color: #64748b;
    cursor: pointer;
    font-size: 0.8rem;
    transition: all 0.15s;
  }

  .reset-btn:hover {
    border-color: #ef4444;
    color: #ef4444;
  }

  .content {
    display: flex;
    flex-direction: column;
    gap: 1.5rem;
  }

  .section {
    width: 100%;
  }

  .charts-grid {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 1.5rem;
  }

  @media (max-width: 900px) {
    .charts-grid {
      grid-template-columns: 1fr;
    }
  }

  @media (max-width: 768px) {
    .main {
      padding: 1rem;
    }

    .meta-banner {
      gap: 1rem;
    }
  }
</style>
