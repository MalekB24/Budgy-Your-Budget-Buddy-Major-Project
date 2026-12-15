// Simple line icons (24 x 24 SVG paths). They inherit the text colour.
const PATHS: Record<string, string> = {
  home: 'M3 10.5 12 3l9 7.5V21h-6v-7H9v7H3z',
  list: 'M8 6h13M8 12h13M8 18h13M3.5 6h.5M3.5 12h.5M3.5 18h.5',
  wallet: 'M3 7h17v13H3zM3 7l13-4v4M16 13.5h1',
  settings: 'M4 21v-7M4 10V3M12 21v-9M12 8V3M20 21v-5M20 12V3M1 14h6M9 8h6M17 16h6',
  plus: 'M12 5v14M5 12h14',
  income: 'M17 7 7 17M17 17H7V7',
  expense: 'M7 17 17 7M7 7h10v10',
  alert: 'M12 3 22 20H2zM12 9.5v4M12 17v.2',
  info: 'M12 2a10 10 0 1 0 0 20a10 10 0 1 0 0-20zM12 11v5.5M12 7.5v.2',
  check: 'M20 6 9 17l-5-5',
  left: 'M15 18l-6-6 6-6',
  right: 'M9 18l6-6-6-6',
  close: 'M18 6 6 18M6 6l12 12',
  trash: 'M3 6h18M8 6V3.5h8V6M19 6l-1 15H6L5 6M10 10.5v6M14 10.5v6',
  edit: 'M16 3.5 20.5 8 8 20.5H3.5V16zM13.5 6l4.5 4.5',
  lock: 'M5 11h14v10H5zM8 11V7.5a4 4 0 0 1 8 0V11',
  filter: 'M3 5h18l-7 8v6l-4 2v-8z',
  trend: 'M3 17l6-6 4 4 8-8M15 7h6v6',
};

export function Icon({ name, size = 22, strokeWidth = 2 }: { name: keyof typeof PATHS | string; size?: number; strokeWidth?: number }) {
  return (
    <svg
      width={size}
      height={size}
      viewBox="0 0 24 24"
      fill="none"
      stroke="currentColor"
      strokeWidth={strokeWidth}
      strokeLinecap="round"
      strokeLinejoin="round"
      aria-hidden="true"
      focusable="false"
    >
      <path d={PATHS[name] ?? ''} />
    </svg>
  );
}
