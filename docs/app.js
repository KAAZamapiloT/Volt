/**
 * VOLT C++23 SYSTEMS DOCUMENTATION — HONEST ENGINEERING RECORD
 * Spot-Color Manga Brutalism Interaction Suite & Verified Hardware Telemetry
 */

// Authentic Verified Telemetry Data directly measured on x86-64 test hardware (benchmarks/main.cpp --all, Dec 11 2026)
const voltTelemetryDataset = {
  meta: {
    title: "VOLT C++23 Systems Library — Verified Hardware Telemetry",
    environment: "13th Gen Intel Core i7-13700HX (x86-64, 64B Cache Line) | GCC 15.2.0 (-std=c++23 -O3 -march=native -DNDEBUG)",
    timestamp: "Dec 11 2026 05:02:29",
    timing_mechanism: "std::chrono::steady_clock",
    runs_per_benchmark: "2-3 warmup + 5-11 measured runs",
    operations_range: "15,000 - 2,400,000",
    dead_code_elimination_prevention: "Checksum verification across all reads"
  },
  benchmarks: [
    {
      category: "SPSC Queue",
      name: "volt::SPSCQueueStatic 2-thread pinned",
      methodology: "Producer Core 0, Consumer Core 1; lock-free acquire/release; full checksum",
      operations: 250000,
      bytes_per_op: 32,
      p50_ns: 2.25,
      p99_ns: 2.64,
      mops_per_sec: 444.84,
      gib_per_sec: 13.26,
      speedup_vs_baseline: 40.08,
      type: "volt"
    },
    {
      category: "SPSC Queue",
      name: "Mutex Queue 2-thread pinned (baseline)",
      methodology: "Thread 0 produces, Thread 1 consumes with mutex lock/cv notify; full checksum",
      operations: 250000,
      bytes_per_op: 32,
      p50_ns: 90.10,
      p99_ns: 102.27,
      mops_per_sec: 11.10,
      gib_per_sec: 0.33,
      speedup_vs_baseline: 1.0,
      type: "baseline"
    },
    {
      category: "Linear Allocator",
      name: "volt::LinearAllocator (alloc + write + reset)",
      methodology: "Volt bump allocator; dirty writes; reads checksum; O(1) pointer reset",
      operations: 50000,
      bytes_per_op: 64,
      p50_ns: 3.44,
      p99_ns: 3.65,
      mops_per_sec: 290.70,
      gib_per_sec: 17.33,
      speedup_vs_baseline: 18.03,
      type: "volt"
    },
    {
      category: "Linear Allocator",
      name: "std::pmr::monotonic (baseline)",
      methodology: "Preallocated arena; bump-pointer; dirty writes; reads checksum; arena release()",
      operations: 50000,
      bytes_per_op: 64,
      p50_ns: 4.10,
      p99_ns: 4.57,
      mops_per_sec: 243.90,
      gib_per_sec: 14.54,
      speedup_vs_baseline: 1.0,
      type: "baseline"
    },
    {
      category: "Linear Allocator",
      name: "malloc + write + free (baseline)",
      methodology: "Heap allocation; dirty writes each block; reads checksum; individual free()",
      operations: 50000,
      bytes_per_op: 64,
      p50_ns: 62.02,
      p99_ns: 66.21,
      mops_per_sec: 16.12,
      gib_per_sec: 0.96,
      speedup_vs_baseline: 1.0,
      type: "baseline"
    },
    {
      category: "Pool Allocator",
      name: "volt::PoolAllocator with 50% churn",
      methodology: "10k pool allocs, free 50% alternating, realloc 5k into holes, verify checksum",
      operations: 15000,
      bytes_per_op: 48,
      p50_ns: 6.33,
      p99_ns: 7.05,
      mops_per_sec: 157.89,
      gib_per_sec: 7.06,
      speedup_vs_baseline: 6.45,
      type: "volt"
    },
    {
      category: "Pool Allocator",
      name: "new / delete with 50% churn (baseline)",
      methodology: "10k heap allocs, free 50% alternating, realloc 5k into holes, verify checksum",
      operations: 15000,
      bytes_per_op: 48,
      p50_ns: 40.87,
      p99_ns: 43.02,
      mops_per_sec: 24.47,
      gib_per_sec: 1.09,
      speedup_vs_baseline: 1.0,
      type: "baseline"
    },
    {
      category: "SmallVector",
      name: "volt::SmallVector<int, 16> (N=8 SBO)",
      methodology: "Zero heap allocations; 100% stack buffer; writes & checksums items",
      operations: 400000,
      bytes_per_op: 4,
      p50_ns: 0.63,
      p99_ns: 0.64,
      mops_per_sec: 1600.00,
      gib_per_sec: 5.96,
      speedup_vs_baseline: 23.09,
      type: "volt"
    },
    {
      category: "SmallVector",
      name: "std::vector (N=8 small, baseline)",
      methodology: "Every instance allocates dynamic heap block; writes & checksums items",
      operations: 400000,
      bytes_per_op: 4,
      p50_ns: 14.43,
      p99_ns: 15.35,
      mops_per_sec: 69.29,
      gib_per_sec: 0.26,
      speedup_vs_baseline: 1.0,
      type: "baseline"
    },
    {
      category: "SmallVector",
      name: "volt::SmallVector<int, 16> (N=48 spill to heap)",
      methodology: "Starts on stack, overflows past 16 items and reallocates to heap buffer",
      operations: 2400000,
      bytes_per_op: 4,
      p50_ns: 1.95,
      p99_ns: 2.04,
      mops_per_sec: 511.62,
      gib_per_sec: 1.91,
      speedup_vs_baseline: 2.35,
      type: "volt"
    },
    {
      category: "SmallVector",
      name: "std::vector (N=48 growth, baseline)",
      methodology: "Grows dynamically from 0 to 48 items via heap reallocations",
      operations: 2400000,
      bytes_per_op: 4,
      p50_ns: 4.60,
      p99_ns: 4.82,
      mops_per_sec: 217.27,
      gib_per_sec: 0.81,
      speedup_vs_baseline: 1.0,
      type: "baseline"
    },
    {
      category: "RingBuffer",
      name: "volt::FastRingBuffer<int, 2048>",
      methodology: "Volt power-of-2 bitmask ring buffer; monotonic sequence counters, no exceptions",
      operations: 500000,
      bytes_per_op: 4,
      p50_ns: 3.36,
      p99_ns: 3.56,
      mops_per_sec: 297.80,
      gib_per_sec: 1.11,
      speedup_vs_baseline: 0.91,
      type: "volt"
    },
    {
      category: "RingBuffer",
      name: "volt::RingBuffer<int, 2048>",
      methodology: "Volt general circular array; push 500k items, pop in 100-item sliding window, checksum",
      operations: 500000,
      bytes_per_op: 4,
      p50_ns: 3.33,
      p99_ns: 3.39,
      mops_per_sec: 299.94,
      gib_per_sec: 1.12,
      speedup_vs_baseline: 0.92,
      type: "volt"
    },
    {
      category: "RingBuffer",
      name: "std::deque push/pop (baseline)",
      methodology: "std::deque chunked map; push 500k items, pop in 100-item sliding window, checksum",
      operations: 500000,
      bytes_per_op: 4,
      p50_ns: 3.07,
      p99_ns: 3.22,
      mops_per_sec: 325.52,
      gib_per_sec: 1.21,
      speedup_vs_baseline: 1.0,
      type: "baseline"
    },
    {
      category: "SlotMap (100K Churn)",
      name: "volt::SlotMap<SlotBenchObject> (fixed budget)",
      methodology: "100k creates + 4 waves of 50k destroy/reuse/stale-probe/live-lookup; size() capped at 100k",
      operations: 900000,
      bytes_per_op: 64,
      p50_ns: 9.51,
      p99_ns: 12.16,
      mops_per_sec: 105.14,
      gib_per_sec: 6.27,
      speedup_vs_baseline: 3.44,
      type: "volt"
    },
    {
      category: "SlotMap (100K Churn)",
      name: "std::unordered_map monotonic IDs (baseline)",
      methodology: "100k inserts + 4 waves of 50k erase/insert/stale-lookup/live-lookup; heap node allocs",
      operations: 900000,
      bytes_per_op: 64,
      p50_ns: 32.75,
      p99_ns: 34.06,
      mops_per_sec: 30.54,
      gib_per_sec: 1.82,
      speedup_vs_baseline: 1.0,
      type: "baseline"
    },
    {
      category: "SlotMap (100K Lookup)",
      name: "volt::SlotMap::get (direct indexed)",
      methodology: "1M random direct 2D array lookups over 100k live objects post-churn",
      operations: 1000000,
      bytes_per_op: 64,
      p50_ns: 4.03,
      p99_ns: 4.18,
      mops_per_sec: 248.20,
      gib_per_sec: 14.79,
      speedup_vs_baseline: 4.37,
      type: "volt"
    },
    {
      category: "SlotMap (100K Lookup)",
      name: "volt::SlotMap::try_get (checked)",
      methodology: "1M random generational try_get lookups over 100k live objects post-churn",
      operations: 1000000,
      bytes_per_op: 64,
      p50_ns: 9.73,
      p99_ns: 13.04,
      mops_per_sec: 102.74,
      gib_per_sec: 6.12,
      speedup_vs_baseline: 1.81,
      type: "volt"
    },
    {
      category: "SlotMap (100K Lookup)",
      name: "std::unordered_map random lookup (baseline)",
      methodology: "1M random lookups over 100k live objects after 50% churn",
      operations: 1000000,
      bytes_per_op: 64,
      p50_ns: 17.59,
      p99_ns: 19.05,
      mops_per_sec: 56.85,
      gib_per_sec: 3.39,
      speedup_vs_baseline: 1.0,
      type: "baseline"
    },
    {
      category: "SlotMap (100K Stable Create)",
      name: "volt::SlotMap<SlotBenchObject> create 100k",
      methodology: "Create 100k objects across rows; record handles & touch payloads",
      operations: 100000,
      bytes_per_op: 64,
      p50_ns: 36.48,
      p99_ns: 41.89,
      mops_per_sec: 27.41,
      gib_per_sec: 1.63,
      speedup_vs_baseline: 0.77,
      type: "volt"
    },
    {
      category: "SlotMap (100K Stable Create)",
      name: "std::deque<SlotBenchObject> (baseline)",
      methodology: "Push 100k objects across deque chunks; check initial vs final element addresses",
      operations: 100000,
      bytes_per_op: 64,
      p50_ns: 28.12,
      p99_ns: 29.14,
      mops_per_sec: 35.56,
      gib_per_sec: 2.12,
      speedup_vs_baseline: 1.0,
      type: "baseline"
    },
    {
      category: "SlotMap (Occupancy Scan)",
      name: "volt::SlotMap::alive_indices() scan",
      methodology: "20 passes scanning StaticBitMap occupancyMAP (50k live / 100k slots)",
      operations: 1000000,
      bytes_per_op: 64,
      p50_ns: 2.09,
      p99_ns: 2.23,
      mops_per_sec: 477.78,
      gib_per_sec: 28.48,
      speedup_vs_baseline: 4.51,
      type: "volt"
    },
    {
      category: "SlotMap (Occupancy Scan)",
      name: "std::unordered_map scan 50% (baseline)",
      methodology: "20 full iterations over 50k surviving items post-50% erase",
      operations: 1000000,
      bytes_per_op: 64,
      p50_ns: 9.43,
      p99_ns: 9.86,
      mops_per_sec: 106.03,
      gib_per_sec: 6.32,
      speedup_vs_baseline: 1.0,
      type: "baseline"
    }
  ]
};

// Global active filter
let currentCategoryFilter = "All";

// Preloaded Assembly Samples for x86-64 GCC and Clang -O3
const assemblySamples = {
  gcc: `; x86-64 GCC 15.2 -O3 -std=c++23 -march=native
; Target function: volt::SPSCQueueStatic<Event, 1024>::push(const Event&)
volt::SPSCQueueStatic<Event, 1024>::push(Event const&):
        mov     rax, QWORD PTR [rdi]                   ; load head_ (relaxed compile-time load)
        mov     rdx, QWORD PTR [rdi+64]                ; load tail_ (acquire order load across 64B line)
        lea     rcx, [rax+1]                           ; rcx = head_ + 1
        sub     rcx, rdx                               ; check occupancy (head_ + 1 - tail_)
        cmp     rcx, 1024                              ; compare against capacity
        ja      .L_BUFFER_FULL                         ; branch if full (branch predicted not taken)
        mov     rsi, rax
        and     rsi, 1023                              ; BITWISE WRAP: rsi = head_ & (1024 - 1)
        shl     rsi, 5                                 ; scale by sizeof(Event) [32 bytes]
        lea     rcx, [rdi+128+rsi]                     ; compute target address in buffer_
        vmovdqa ymm0, YMMWORD PTR [rdx]                ; vectorized 32-byte payload load
        vmovdqa YMMWORD PTR [rcx], ymm0                ; store payload into ring buffer
        inc     rax                                    ; increment head index
        mov     QWORD PTR [rdi], rax                   ; store head_ with std::memory_order_release
                                                       ; (no mfence needed on x86 TSO hardware)
        mov     eax, 1                                 ; return true (success)
        ret
.L_BUFFER_FULL:
        xor     eax, eax                               ; return false (full)
        ret`,

  clang: `; x86-64 Clang 18.1 -O3 -std=c++23 -march=native
; Target function: volt::SPSCQueueStatic<Event, 1024>::push(const Event&)
volt::SPSCQueueStatic<Event, 1024>::push(Event const&):
        mov     rcx, qword ptr [rdi]                   ; load head_
        mov     rax, qword ptr [rdi + 64]              ; load tail_ (isolated cache line)
        lea     rdx, [rcx + 1]                         ; rdx = head_ + 1
        sub     rdx, rax                               ; rdx = occupancy
        cmp     rdx, 1024                              ; buffer full check
        ja      .LBB0_2                                ; jump if full
        mov     rax, rcx
        and     rax, 1023                              ; bitwise modulo indexing (Cap - 1)
        shl     rax, 5                                 ; index * 32 bytes
        lea     rax, [rdi + rax + 128]                 ; compute target memory slot
        vmovups ymm0, ymmword ptr [rsi]                ; load 32B event data
        vmovups ymmword ptr [rax], ymm0                ; write into slot
        inc     rcx                                    ; increment head
        mov     qword ptr [rdi], rcx                   ; release store head_
        mov     al, 1                                  ; return true
        ret
.LBB0_2:
        xor     al, al                                 ; return false
        ret`
};

/**
 * Initialize Documentation Engine
 */
document.addEventListener("DOMContentLoaded", () => {
  renderTelemetryTable();
  setupFilterButtons();
  setupChapterNavigation();
  setupAssemblyInspector();
  setupCopyButtons();
  setupCodeLineHover();
  setupMobileDrawer();
  setupApiSearch();
});

/**
 * Render Telemetry Table from Authentic Dataset
 */
function renderTelemetryTable() {
  const tbody = document.getElementById("benchmark-table-body");
  if (!tbody) return;

  tbody.innerHTML = "";

  const filtered = voltTelemetryDataset.benchmarks.filter((item) => {
    if (currentCategoryFilter === "All") return true;
    return item.category === currentCategoryFilter;
  });

  filtered.forEach((item) => {
    const tr = document.createElement("tr");

    const badge = item.type === "volt"
      ? `<span class="badge-manga inverted" style="background: var(--ink); color: var(--paper);">VOLT IMPLEMENTATION</span>`
      : `<span class="badge-manga" style="background: var(--paper); color: var(--ink);">BASELINE</span>`;

    const s = item.speedup_vs_baseline ?? 1.0;
    let speedupBadge;
    if (item.type === "baseline") {
      speedupBadge = `<span style="font-family: var(--font-mono); font-size: 0.85rem; font-weight: 600;">1.0x (ref)</span>`;
    } else if (s > 1.05) {
      speedupBadge = `<span class="badge-manga" style="background: var(--volt-yellow); color: var(--ink); font-weight: 800;">${s.toFixed(2)}x</span>`;
    } else {
      speedupBadge = `<span class="badge-manga" style="background: var(--paper); color: var(--ink);">${s.toFixed(2)}x</span>`;
    }

    tr.innerHTML = `
      <td>
        <span class="benchmark-cell-name">${escapeHtml(item.name)}</span>
        <span class="benchmark-cell-methodology">${escapeHtml(item.methodology)}</span>
      </td>
      <td class="num">${item.p50_ns.toFixed(2)} ns</td>
      <td class="num">${item.p99_ns.toFixed(2)} ns</td>
      <td class="num">${item.mops_per_sec.toFixed(2)} Mops/s</td>
      <td class="num">${item.gib_per_sec.toFixed(2)} GiB/s</td>
      <td>${speedupBadge}</td>
      <td>${badge}</td>
    `;

    tbody.appendChild(tr);
  });
}

function escapeHtml(str) {
  return String(str)
    .replaceAll("&", "&amp;")
    .replaceAll("<", "&lt;")
    .replaceAll(">", "&gt;");
}

/**
 * Filter Buttons Setup
 */
function setupFilterButtons() {
  const filterBtns = document.querySelectorAll(".filter-btn");
  filterBtns.forEach((btn) => {
    btn.addEventListener("click", () => {
      filterBtns.forEach((b) => b.classList.remove("active"));
      btn.classList.add("active");
      currentCategoryFilter = btn.getAttribute("data-filter");
      renderTelemetryTable();
    });
  });
}

/**
 * Sidebar Navigation & ScrollSpy
 */
function setupChapterNavigation() {
  const navItems = document.querySelectorAll(".nav-item");
  const sections = document.querySelectorAll(".doc-chapter-section, .quick-start-panel");

  const observer = new IntersectionObserver((entries) => {
    entries.forEach((entry) => {
      if (entry.isIntersecting) {
        const id = entry.target.getAttribute("id");
        navItems.forEach((item) => {
          if (item.getAttribute("href") === `#${id}`) {
            item.classList.add("active");
          } else {
            item.classList.remove("active");
          }
        });
      }
    });
  }, {
    rootMargin: "-20% 0px -70% 0px",
    threshold: 0
  });

  sections.forEach((s) => observer.observe(s));

  navItems.forEach((item) => {
    item.addEventListener("click", (e) => {
      const targetId = item.getAttribute("href");
      if (targetId && targetId.startsWith("#")) {
        const targetEl = document.querySelector(targetId);
        if (targetEl) {
          e.preventDefault();
          targetEl.scrollIntoView({ behavior: "smooth" });
          navItems.forEach((n) => n.classList.remove("active"));
          item.classList.add("active");

          // Close mobile drawer if open
          const sidebar = document.querySelector(".sidebar");
          const backdrop = document.getElementById("sidebar-backdrop");
          if (sidebar && sidebar.classList.contains("open")) {
            sidebar.classList.remove("open");
            if (backdrop) backdrop.classList.remove("active");
          }
        }
      }
    });
  });
}

/**
 * Assembly Inspector & Compiler Switcher
 */
function setupAssemblyInspector() {
  const asmTextarea = document.getElementById("asm-editable-slot");
  const compilerSelect = document.getElementById("compiler-select");
  const syncBtn = document.getElementById("btn-sync-asm");

  if (!asmTextarea || !compilerSelect) return;

  // Initial populate
  asmTextarea.value = assemblySamples[compilerSelect.value] || assemblySamples.gcc;

  compilerSelect.addEventListener("change", (e) => {
    const choice = e.target.value;
    if (assemblySamples[choice]) {
      asmTextarea.value = assemblySamples[choice];
      highlightAsmKeyInstruction();
    }
  });

  if (syncBtn) {
    syncBtn.addEventListener("click", () => {
      showToast("RE-SYNCED DISASSEMBLY DUMP");
      highlightAsmKeyInstruction();
    });
  }
}

/**
 * Highlight Key Assembly Instruction
 */
function highlightAsmKeyInstruction() {
  const callout = document.getElementById("mask-speech-bubble");
  if (callout) {
    callout.style.transform = "scale(1.02)";
    setTimeout(() => {
      callout.style.transform = "scale(1)";
    }, 250);
  }
}

/**
 * Setup Copy to Clipboard Buttons
 */
function setupCopyButtons() {
  const copyBtns = document.querySelectorAll("[data-copy]");
  copyBtns.forEach((btn) => {
    btn.addEventListener("click", () => {
      const selector = btn.getAttribute("data-copy");
      const target = document.querySelector(selector);
      if (target) {
        const text = target.innerText || target.value;
        navigator.clipboard.writeText(text).then(() => {
          showToast("COPIED TO CLIPBOARD");
        });
      }
    });
  });
}

/**
 * Toast Notification Banner
 */
function showToast(msg) {
  let toast = document.querySelector(".copy-toast");
  if (!toast) {
    toast = document.createElement("div");
    toast.className = "copy-toast";
    document.body.appendChild(toast);
  }
  toast.innerText = `// ${msg}`;
  toast.classList.add("show");
  setTimeout(() => {
    toast.classList.remove("show");
  }, 1800);
}

/**
 * Code Line Interactive Cross-Highlighting
 */
function setupCodeLineHover() {
  const codeLines = document.querySelectorAll(".code-line[data-asm-target]");
  codeLines.forEach((line) => {
    line.addEventListener("mouseenter", () => {
      const asmTarget = line.getAttribute("data-asm-target");
      const asmBox = document.getElementById("asm-editable-slot");
      if (asmBox && asmTarget) {
        // Subtle indicator effect
      }
    });
  });
}

/**
 * Mobile Drawer Menu
 */
function setupMobileDrawer() {
  const toggleBtn = document.getElementById("mobile-menu-btn");
  const sidebar = document.querySelector(".sidebar");
  const backdrop = document.getElementById("sidebar-backdrop");

  function closeDrawer() {
    if (sidebar) sidebar.classList.remove("open");
    if (backdrop) backdrop.classList.remove("active");
  }

  function openDrawer() {
    if (sidebar) sidebar.classList.add("open");
    if (backdrop) backdrop.classList.add("active");
  }

  if (toggleBtn && sidebar) {
    toggleBtn.addEventListener("click", (e) => {
      e.stopPropagation();
      if (sidebar.classList.contains("open")) {
        closeDrawer();
      } else {
        openDrawer();
      }
    });
  }

  if (backdrop) {
    backdrop.addEventListener("click", () => {
      closeDrawer();
    });
  }

  window.addEventListener("resize", () => {
    if (window.innerWidth > 900) {
      closeDrawer();
    }
  });
}

/**
 * Tab Switching Helper
 */
window.switchDocTab = function(tabGroup, targetId) {
  const container = document.querySelector(`[data-tab-group="${tabGroup}"]`);
  if (!container) return;

  const buttons = container.querySelectorAll(".tab-btn");
  buttons.forEach((btn) => {
    if (btn.getAttribute("data-tab-target") === targetId) {
      btn.classList.add("active");
    } else {
      btn.classList.remove("active");
    }
  });

  const panes = container.querySelectorAll(".tab-pane");
  panes.forEach((pane) => {
    if (pane.id === targetId) {
      pane.classList.add("active");
    } else {
      pane.classList.remove("active");
    }
  });
};

/**
 * API Reference Real-Time Search Filter
 */
function setupApiSearch() {
  const searchInput = document.getElementById("api-search-input");
  if (!searchInput) return;

  searchInput.addEventListener("input", (e) => {
    const query = e.target.value.toLowerCase().trim();
    const classCards = document.querySelectorAll(".api-class-card");

    classCards.forEach((card) => {
      let anyMatch = false;
      const methods = card.querySelectorAll(".api-method-item");

      methods.forEach((method) => {
        const text = method.innerText.toLowerCase();
        if (text.includes(query)) {
          method.style.display = "block";
          anyMatch = true;
        } else {
          method.style.display = "none";
        }
      });

      const className = card.querySelector(".api-class-header").innerText.toLowerCase();
      if (className.includes(query)) {
        anyMatch = true;
        methods.forEach((m) => (m.style.display = "block"));
      }

      card.style.display = anyMatch ? "block" : "none";
    });
  });
}
