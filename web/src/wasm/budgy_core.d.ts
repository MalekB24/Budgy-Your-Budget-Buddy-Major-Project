// Type description of the WebAssembly module built from src/web/BudgyWeb.cpp.
// (Hand-written to match the EMSCRIPTEN_BINDINGS block in that file.)
export interface BudgyWebEngine {
  loadSavedText(text: string): string;
  savedText(): string;
  checkSavedText(text: string): string;
  lastStorageError(): string;
  startFresh(balanceText: string): string;
  setStartingBalance(balanceText: string): string;
  addTransaction(isIncome: boolean, amount: string, description: string, category: string, date: string): string;
  removeTransaction(index: number): boolean;
  setBudget(category: string, limit: string): string;
  removeBudget(category: string): boolean;
  getSixMonthProjection(incomeText: string, expenseText: string): string;
  reset(): void;
  summaryJson(month: string): string;
  transactionsJson(month: string, category: string, type: string): string;
  monthsJson(): string;
  categoriesJson(): string;
  isValidDate(date: string): boolean;
  formatCents(cents: number): string;
  delete(): void;
}

export interface BudgyModule {
  BudgyWebEngine: { new (): BudgyWebEngine };
}

declare function createBudgyModule(options?: Record<string, unknown>): Promise<BudgyModule>;
export default createBudgyModule;
