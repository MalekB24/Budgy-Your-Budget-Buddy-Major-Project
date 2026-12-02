// Create a category budget or edit its monthly limit. Saving an existing
// category updates its one budget (BudgetManager::addBudget).
import { useState, type FormEvent } from 'react';
import { Icon } from './Icon';
import { CategoryChips, Sheet } from './ui';

export function BudgetSheet({ editCategory, initialLimit, categories, onSave, onClose }: {
  editCategory?: string;
  initialLimit?: string;
  categories: string[];
  onSave: (category: string, limit: string) => Promise<string>;
  onClose: () => void;
}) {
  const [category, setCategory] = useState(editCategory ?? '');
  const [limit, setLimit] = useState(initialLimit ?? '');
  const [error, setError] = useState('');
  const spendingCategories = categories.filter((c) => c !== 'Salary');

  const submit = async (event: FormEvent) => {
    event.preventDefault();
    setError(await onSave(category, limit));
  };

  return (
    <Sheet title={editCategory ? `Edit ${editCategory} limit` : 'Set a monthly budget'} onClose={onClose}>
      <form className="form" onSubmit={submit} noValidate>
        {!editCategory && (
          <div className="field">
            <label className="field-label" htmlFor="budget-category">Category</label>
            <input id="budget-category" className="input" value={category} maxLength={40} placeholder="e.g. Food"
              onChange={(event) => setCategory(event.target.value)} />
            <CategoryChips categories={spendingCategories} value={category} onPick={setCategory} />
            <span className="help">If this category already has a budget, its limit is updated.</span>
          </div>
        )}
        <label className="field">
          <span className="field-label">Monthly limit</span>
          <span className="money-input large">
            <span aria-hidden="true">$</span>
            <input inputMode="decimal" autoComplete="off" placeholder="0.00" value={limit}
              onChange={(event) => setLimit(event.target.value)} autoFocus={Boolean(editCategory)} />
          </span>
          <span className="help">Repeats every month. Only expenses in this category count toward it.</span>
        </label>
        {error && <p className="callout callout-exceeded" role="alert"><Icon name="alert" size={18} /><span>{error}</span></p>}
        <div className="row gap sticky-actions">
          <button type="button" className="btn btn-outline grow" onClick={onClose}>Cancel</button>
          <button type="submit" className="btn btn-primary grow"><Icon name="check" />Save budget</button>
        </div>
      </form>
    </Sheet>
  );
}
