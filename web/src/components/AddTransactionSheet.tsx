// Form for recording an income or expense. Validation happens in C++;
// this form only shows the message and highlights the field.
import { useEffect, useRef, useState, type FormEvent } from 'react';
import type { AddResult } from '../engine';
import { todayISO } from '../dates';
import { Icon } from './Icon';
import { CategoryChips, Sheet } from './ui';

export function AddTransactionSheet({ initialType, categories, onSave, onClose }: {
  initialType: 'income' | 'expense';
  categories: string[];
  onSave: (isIncome: boolean, amount: string, description: string, category: string, date: string) => Promise<AddResult>;
  onClose: () => void;
}) {
  const [type, setType] = useState(initialType);
  const [amount, setAmount] = useState('');
  const [description, setDescription] = useState('');
  const [category, setCategory] = useState(initialType === 'income' ? 'Salary' : '');
  const [date, setDate] = useState(todayISO());
  const [result, setResult] = useState<AddResult | null>(null);
  const [saving, setSaving] = useState(false);
  const amountRef = useRef<HTMLInputElement>(null);

  useEffect(() => { amountRef.current?.focus(); }, []);

  const submit = async (event: FormEvent) => {
    event.preventDefault();
    if (saving) return;
    setSaving(true);
    const outcome = await onSave(type === 'income', amount, description, category, date);
    setSaving(false);
    setResult(outcome);
  };

  const invalid = (field: AddResult['field']) => result?.field === field;

  return (
    <Sheet title={type === 'income' ? 'Add income' : 'Add expense'} onClose={onClose}>
      <form className="form" onSubmit={submit} noValidate>
        <div className="segmented type-toggle" role="radiogroup" aria-label="Transaction type">
          {(['expense', 'income'] as const).map((key) => (
            <button type="button" key={key} role="radio" aria-checked={type === key}
              className={`${type === key ? 'on' : ''} ${key}`} onClick={() => setType(key)}>
              <Icon name={key} size={18} />{key === 'income' ? 'Income' : 'Expense'}
            </button>
          ))}
        </div>

        <label className="field">
          <span className="field-label">Amount</span>
          <span className={`money-input large ${invalid('amount') ? 'invalid' : ''}`}>
            <span aria-hidden="true">$</span>
            <input ref={amountRef} inputMode="decimal" autoComplete="off" placeholder="0.00" value={amount}
              onChange={(event) => setAmount(event.target.value)} aria-invalid={invalid('amount')} />
          </span>
        </label>

        <label className="field">
          <span className="field-label">Description</span>
          <input className={`input ${invalid('description') ? 'invalid' : ''}`} value={description} maxLength={80}
            placeholder={type === 'income' ? 'e.g. Paycheck' : 'e.g. Lunch with friends'}
            onChange={(event) => setDescription(event.target.value)} aria-invalid={invalid('description')} />
        </label>

        <div className="field">
          <label className="field-label" htmlFor="category-input">Category</label>
          <input id="category-input" className={`input ${invalid('category') ? 'invalid' : ''}`} value={category} maxLength={40}
            placeholder="Pick one below or type your own" onChange={(event) => setCategory(event.target.value)}
            aria-invalid={invalid('category')} />
          <CategoryChips categories={categories} value={category} onPick={setCategory} />
        </div>

        <label className="field">
          <span className="field-label">Date</span>
          <input className={`input ${invalid('date') ? 'invalid' : ''}`} type="date" value={date} max="9999-12-31"
            onChange={(event) => setDate(event.target.value)} aria-invalid={invalid('date')} />
        </label>

        {result?.error && (
          <p className="callout callout-exceeded" role="alert"><Icon name="alert" size={18} /><span>{result.error}</span></p>
        )}

        <div className="row gap sticky-actions">
          <button type="button" className="btn btn-outline grow" onClick={onClose}>Cancel</button>
          <button type="submit" className="btn btn-primary grow" disabled={saving}>
            <Icon name="check" />{type === 'income' ? 'Save income' : 'Save expense'}
          </button>
        </div>
      </form>
    </Sheet>
  );
}
