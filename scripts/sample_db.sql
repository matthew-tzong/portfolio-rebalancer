-- Sample portfolio DB for testing

-- Owned assets
CREATE TABLE IF NOT EXISTS holdings (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  ticker TEXT NOT NULL,
  category TEXT NOT NULL,
  shares INTEGER NOT NULL DEFAULT 0,
  target_weight_pct INTEGER NOT NULL DEFAULT 0
);

-- Grouped assets by purchase date
CREATE TABLE IF NOT EXISTS lots (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  holding_id INTEGER NOT NULL,
  shares INTEGER NOT NULL DEFAULT 0,
  cost_basis INTEGER NOT NULL DEFAULT 0,
  acquisition_date TEXT NOT NULL,
  FOREIGN KEY (holding_id) REFERENCES holdings(id)
);

-- Categories of assets
CREATE TABLE IF NOT EXISTS categories (
  category_name TEXT PRIMARY KEY,
  target_weight_pct INTEGER NOT NULL DEFAULT 0
);

-- Mapping of tickers to proxy tickers for wash sale avoidance
CREATE TABLE IF NOT EXISTS proxy_mapping (
  ticker TEXT PRIMARY KEY,
  proxy_ticker TEXT NOT NULL
);

-- Sample data
INSERT INTO holdings (ticker, category, shares, target_weight_pct) VALUES
  ('VOO', 'US Equity', 100000000, 2500),
  ('BND', 'Bonds', 50000000, 1500),
  ('VTI', 'US Equity', 25000000, 2500);

INSERT INTO lots (holding_id, shares, cost_basis, acquisition_date) VALUES
  (1, 100000000, 4000000, '2022-01-15'),
  (2, 50000000, 2500000, '2023-06-01'),
  (3, 25000000, 5500000, '2024-01-10');
