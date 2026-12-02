// Small reusable building blocks shared by the screens.
import { useEffect, useRef, type ReactNode } from 'react';
import type { BudgetStatus, BudgetView, TransactionView } from '../engine';
import { dateLabel } from '../dates';
import { Icon } from './Icon';

/** Status shown as icon + words + colour, so it never relies on colour alone. */
export function StatusPill({ status, label }: { status: BudgetStatus; label: string }) {
  const icon = status === 'exceeded' || status === 'reached' ? 'alert' : status === 'near' ? 'info' : 'check';
  return (
    <span className={`pill pill-${status}`}>
      <Icon name={icon} size={15} strokeWidth={2.4} />
      {label}
    </span>
  );
}

export function ProgressBar({ percent, status }: { percent: number; status: BudgetStatus }) {
  const width = Math.max(0, Math.min(100, percent));
  return (
    <div className="progress" role="progressbar" aria-valuemin={0} aria-valuemax={100} aria-valuenow={width}
      aria-label={`${percent}% of limit used`}>
      <div className={`progress-fill fill-${status}`} style={{ width: `${width}%` }} />
    </div>
  );
}

export function BudgetCard({ budget, compact, onEdit, onRemove }: {
  budget: BudgetView;
  compact?: boolean;
  onEdit?: () => void;
  onRemove?: () => void;
}) {
  return (
    <article className={`card budget-card ${budget.isAlert ? 'budget-alert' : ''} ${compact ? 'compact' : ''}`}>
      <div className="row between">
        <h3 className="budget-name">{budget.category}</h3>
        <StatusPill status={budget.status} label={budget.statusLabel} />
      </div>
      <ProgressBar percent={budget.percent} status={budget.status} />
      <div className="row between muted small">
        <span>Spent <strong className="ink">{budget.spent.text}</strong> of {budget.limit.text}</span>
        <span className="ink strong">{budget.percent}%</span>
      </div>
      <p className={`budget-remaining ${budget.remaining.cents < 0 ? 'negative' : ''}`}>
        {budget.remaining.cents < 0 ? `${budget.over.text} over limit` : `${budget.remaining.text} left`}
      </p>
      {!compact && budget.isAlert && (
        <p className={`callout callout-${budget.status}`} role="status">
          <Icon name="alert" size={18} />
          <span>{budget.alertMessage}</span>
        </p>
      )}
      {(onEdit || onRemove) && (
        <div className="row gap">
          {onEdit && <button className="btn btn-outline btn-small grow" onClick={onEdit}><Icon name="edit" size={18} />Edit limit</button>}
          {onRemove && <button className="btn btn-outline btn-small grow" onClick={onRemove}><Icon name="trash" size={18} />Remove</button>}
        </div>
      )}
    </article>
  );
}

export function TransactionRow({ item, onDelete }: { item: TransactionView; onDelete?: () => void }) {
  const income = item.type === 'income';
  return (
    <li className="tx-row">
      <span className={`tx-icon ${income ? 'tx-income' : 'tx-expense'}`}>
        <Icon name={income ? 'income' : 'expense'} size={19} />
      </span>
      <div className="tx-main">
        <span className="tx-desc">{item.description}</span>
        <span className="tx-meta">{item.category} · {dateLabel(item.date)}</span>
      </div>
      <div className="tx-amount-col">
        <span className={`tx-amount ${income ? 'amount-income' : 'amount-expense'}`}>
          {income ? '+' : '−'}{item.amount.text}
        </span>
        <span className="tx-type">{income ? 'Income' : 'Expense'}</span>
      </div>
      {onDelete && (
        <button className="icon-btn" onClick={onDelete} aria-label={`Delete ${item.description}`}>
          <Icon name="trash" size={19} />
        </button>
      )}
    </li>
  );
}

/** A panel that slides up from the bottom on phones and is centred on desktop. */
export function Sheet({ title, onClose, children }: { title: string; onClose: () => void; children: ReactNode }) {
  const ref = useRef<HTMLDivElement>(null);
  useEffect(() => {
    const onKey = (event: KeyboardEvent) => { if (event.key === 'Escape') onClose(); };
    window.addEventListener('keydown', onKey);
    document.body.classList.add('no-scroll');
    return () => {
      window.removeEventListener('keydown', onKey);
      document.body.classList.remove('no-scroll');
    };
  }, [onClose]);
  return (
    <div className="backdrop" onMouseDown={(event) => { if (event.target === event.currentTarget) onClose(); }}>
      <div className="sheet" role="dialog" aria-modal="true" aria-label={title} ref={ref}>
        <header className="sheet-header">
          <h2>{title}</h2>
          <button className="icon-btn" onClick={onClose} aria-label="Close"><Icon name="close" /></button>
        </header>
        <div className="sheet-body">{children}</div>
      </div>
    </div>
  );
}

export function Dialog({ tone = 'danger', icon = 'alert', title, message, children }: {
  tone?: 'danger' | 'warning' | 'neutral';
  icon?: string;
  title: string;
  message: ReactNode;
  children: ReactNode;
}) {
  return (
    <div className="backdrop center">
      <div className="dialog" role="alertdialog" aria-modal="true" aria-label={title}>
        <div className="row gap-s">
          <span className={`dialog-icon tone-${tone}`}><Icon name={icon} /></span>
          <h2>{title}</h2>
        </div>
        <div className="dialog-message">{message}</div>
        <div className="row gap">{children}</div>
      </div>
    </div>
  );
}

export function MonthPicker({ label, onPrevious, onNext, note, noteTone }: {
  label: string;
  onPrevious: () => void;
  onNext: () => void;
  note?: string;
  noteTone?: 'alert' | 'muted';
}) {
  return (
    <div className="card month-picker">
      <button className="icon-btn" onClick={onPrevious} aria-label="Previous month"><Icon name="left" /></button>
      <div className="month-picker-text">
        <strong>{label}</strong>
        {note && <span className={noteTone === 'alert' ? 'text-alert small' : 'muted small'}>{note}</span>}
      </div>
      <button className="icon-btn" onClick={onNext} aria-label="Next month"><Icon name="right" /></button>
    </div>
  );
}

export function EmptyState({ icon, title, text, action }: { icon: string; title: string; text: string; action?: ReactNode }) {
  return (
    <div className="card empty">
      <span className="empty-icon"><Icon name={icon} size={28} /></span>
      <h3>{title}</h3>
      <p className="muted">{text}</p>
      {action}
    </div>
  );
}

/** Tap-to-pick category chips. */
export function CategoryChips({ categories, value, onPick }: { categories: string[]; value: string; onPick: (c: string) => void }) {
  return (
    <div className="chips" role="group" aria-label="Category suggestions">
      {categories.map((category) => (
        <button
          type="button"
          key={category}
          className={`chip ${value.trim().toLowerCase() === category.toLowerCase() ? 'chip-on' : ''}`}
          onClick={() => onPick(category)}
          aria-pressed={value.trim().toLowerCase() === category.toLowerCase()}
        >
          {category}
        </button>
      ))}
    </div>
  );
}
