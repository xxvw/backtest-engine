<script lang="ts">
  import { createEventDispatcher } from 'svelte';
  import type { BacktestReport } from '../types';

  export let multiple = false;

  const dispatch = createEventDispatcher<{ load: BacktestReport | BacktestReport[] }>();

  let dragging = false;
  let error = '';
  let fileInput: HTMLInputElement;

  function handleDragOver(e: DragEvent) {
    e.preventDefault();
    dragging = true;
  }

  function handleDragLeave() {
    dragging = false;
  }

  function handleDrop(e: DragEvent) {
    e.preventDefault();
    dragging = false;
    const files = e.dataTransfer?.files;
    if (files) processFiles(files);
  }

  function handleFileChange(e: Event) {
    const target = e.target as HTMLInputElement;
    if (target.files) processFiles(target.files);
  }

  async function processFiles(files: FileList) {
    error = '';
    const results: BacktestReport[] = [];

    for (const file of Array.from(files)) {
      if (!file.name.endsWith('.json')) {
        error = 'JSONファイルのみ対応しています';
        continue;
      }
      try {
        const text = await file.text();
        const report = JSON.parse(text) as BacktestReport;
        results.push(report);
      } catch {
        error = `ファイルの読み込みに失敗しました: ${file.name}`;
      }
    }

    if (results.length === 0) return;

    if (multiple) {
      dispatch('load', results);
    } else {
      dispatch('load', results[0]);
    }
  }
</script>

<div
  class="upload-zone"
  class:dragging
  on:dragover={handleDragOver}
  on:dragleave={handleDragLeave}
  on:drop={handleDrop}
  on:click={() => fileInput.click()}
  role="button"
  tabindex="0"
  on:keydown={(e) => e.key === 'Enter' && fileInput.click()}
>
  <input
    bind:this={fileInput}
    type="file"
    accept=".json"
    {multiple}
    class="hidden"
    on:change={handleFileChange}
  />

  <div class="upload-content">
    <div class="upload-icon">
      <svg xmlns="http://www.w3.org/2000/svg" width="48" height="48" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round">
        <path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4" />
        <polyline points="17 8 12 3 7 8" />
        <line x1="12" y1="3" x2="12" y2="15" />
      </svg>
    </div>
    <p class="upload-title">
      {#if multiple}
        JSONレポートをドロップ（最大5件）
      {:else}
        JSONレポートをドロップ
      {/if}
    </p>
    <p class="upload-sub">またはクリックしてファイルを選択</p>
  </div>
</div>

{#if error}
  <p class="error-msg">{error}</p>
{/if}

<style>
  .upload-zone {
    border: 2px dashed #2a2a2a;
    border-radius: 12px;
    padding: 3rem 2rem;
    text-align: center;
    cursor: pointer;
    transition: all 0.2s ease;
    background: #1a1a1a;
    user-select: none;
  }

  .upload-zone:hover,
  .upload-zone.dragging {
    border-color: #00b4d8;
    background: rgba(0, 180, 216, 0.05);
  }

  .upload-zone.dragging .upload-icon {
    color: #00b4d8;
    transform: scale(1.1);
  }

  .upload-content {
    display: flex;
    flex-direction: column;
    align-items: center;
    gap: 0.75rem;
  }

  .upload-icon {
    color: #4a5568;
    transition: all 0.2s ease;
  }

  .upload-title {
    color: #e2e8f0;
    font-size: 1.1rem;
    font-weight: 500;
    margin: 0;
  }

  .upload-sub {
    color: #64748b;
    font-size: 0.875rem;
    margin: 0;
  }

  .hidden {
    display: none;
  }

  .error-msg {
    color: #ef4444;
    font-size: 0.875rem;
    margin-top: 0.5rem;
    text-align: center;
  }
</style>
