interface CPUData {
  total_percent: number;
  per_core: number[];
  load_avg: [number, number, number];
}

interface MemoryData {
  total_kb: number;
  used_kb: number;
  available_kb: number;
  swap_total_kb: number;
  swap_used_kb: number;
}

interface ProcessData {
  pid: number;
  name: string;
  user: string;
  state: string;
  cpu_percent: number;
  mem_percent: number;
  rss_kb: number;
}

interface Snapshot {
  cpu: CPUData;
  memory: MemoryData;
  processes: ProcessData[];
}

function formatKB(kb: number): string {
  if (kb < 1024) return kb + ' KB';
  if (kb < 1048576) return (kb / 1024).toFixed(1) + ' MB';
  return (kb / 1048576).toFixed(2) + ' GB';
}

function updateUI(data: Snapshot): void {
  const cpuPercent = data.cpu.total_percent.toFixed(1);
  const cpuBar = document.getElementById('cpu-bar') as HTMLElement;
  cpuBar.style.width = cpuPercent + '%';
  document.getElementById('cpu-percent')!.textContent = cpuPercent + '%';

  const coresDiv = document.getElementById('cpu-cores')!;
  coresDiv.innerHTML = '';
  data.cpu.per_core.forEach((p, i) => {
    const core = document.createElement('div');
    core.className = 'core';
    core.innerHTML = `C${i}: <span>${p.toFixed(1)}%</span>`;
    coresDiv.appendChild(core);
  });

  document.getElementById('load-1')!.textContent = data.cpu.load_avg[0].toFixed(2);
  document.getElementById('load-5')!.textContent = data.cpu.load_avg[1].toFixed(2);
  document.getElementById('load-15')!.textContent = data.cpu.load_avg[2].toFixed(2);

  const totalMem = data.memory.total_kb;
  const usedMem = data.memory.used_kb;
  const memPercent = totalMem > 0 ? (usedMem / totalMem) * 100 : 0;
  const memBar = document.getElementById('mem-bar') as HTMLElement;
  memBar.style.width = memPercent.toFixed(1) + '%';
  document.getElementById('mem-text')!.textContent =
    formatKB(usedMem) + ' / ' + formatKB(totalMem);

  document.getElementById('swap-text')!.textContent =
    formatKB(data.memory.swap_used_kb) + ' / ' + formatKB(data.memory.swap_total_kb);

  const tbody = document.getElementById('proc-body') as HTMLTableSectionElement;
  tbody.innerHTML = '';
  data.processes.forEach(p => {
    const row = tbody.insertRow();
    row.insertCell().textContent = String(p.pid);
    row.insertCell().textContent = p.name;
    row.insertCell().textContent = p.user;
    row.insertCell().textContent = p.state;
    row.insertCell().textContent = p.cpu_percent.toFixed(1);
    row.insertCell().textContent = p.mem_percent.toFixed(1);
    row.insertCell().textContent = formatKB(p.rss_kb);
  });
}

function fetchData(): void {
  fetch('/data')
    .then(res => {
      if (!res.ok) throw new Error('HTTP ' + res.status);
      return res.json();
    })
    .then((data: Snapshot) => updateUI(data))
    .catch(err => console.error('Failed to fetch metrics:', err));
}

fetchData();
setInterval(fetchData, 1000);