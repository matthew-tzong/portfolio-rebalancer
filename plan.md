# Portfolio Rebalancing Engine - Implementation Plan

## Overview

**Inputs:** SQLite DB (portfolio, lots, targets) + Yahoo Finance API (prices)

**Flow:** Optimizer computes Total Score from drift, tax, and transaction factors → outputs recommendations (`--report`) or applies updates (`--execute`)

**Principle:** Only recommend trades when benefit (reduced risk/drift) outweighs cost (taxes + fees). Rebalancing to target is the *objective*; wash sale avoidance is a *constraint*.

---

## Total Score Formula

```
Total Score = DriftScore + TaxScore + TransactionScore
```

DriftScore: Calculates distance each holding/category is from the target amount, square it to penalize large outliers exponentially
TaxScore: Identify when to tax loss harvest, penalize short term stocks higher than long term (capital gains)
TransactionScore: Fixed brokerage prices and any other transaction fees.


## SQLite Schema

| Table | Purpose |
|-------|---------|
| `holdings` | ticker, category, shares, target_weight_pct |
| `lots` | holding_id, shares, cost_basis, acquisition_date |
| `proxy_mapping` | ticker, proxy_ticker (VOO→VTI for TLH) |
| `categories` | category_name, target_weight_pct |
| `trades` | Executed trades log (after --execute) |
| `wash_sale_periods` | ticker, disposition_date (30-day tracking) |

---

## Project Structure

```
portfolio-rebalancer/
├── CMakeLists.txt
├── plan.md
├── src/
│   ├── main.cpp
│   ├── db/           # schema, repository
│   ├── prices/       # Yahoo provider
│   ├── optimizer/    # scorer, lot_selector, optimizer loop
│   ├── wash_sale/    # checker + proxy mapping
│   └── cli/          # report formatting
├── tests/
└── README.md
```

## Feature 1: Foundation

**Goal:** Build system, DB schema, load portfolio from SQLite.

### Deliverables

- [x] CMake setup (C++17, SQLite3, libcurl, nlohmann/json)
- [x] SQLite schema: `holdings`, `lots`, `categories`, `proxy_mapping`
- [x] DB repository: load holdings + lots from DB
- [x] Portfolio structs: `Holding`, `Lot`, `Portfolio`
- [x] Minimal CLI that prints portfolio summary from DB

### Acceptance

- [x] `./rebalance --db path/to/portfolio.db` prints holdings and lots from DB.

---

## Feature 2: Yahoo Finance Prices

**Goal:** Fetch live prices for all tickers in portfolio.

### Deliverables

- [ ] `PriceProvider` interface
- [ ] `YahooPriceProvider`: HTTP fetch via libcurl, parse JSON
- [ ] Endpoint: `https://query1.finance.yahoo.com/v8/finance/chart/{ticker}`
- [ ] Add portfolio with current prices (market value per lot)

### Acceptance

- Given DB with holdings, engine fetches prices from Yahoo and prints portfolio with current values.

---

## Feature 3: Drift Score

**Goal:** Compute DriftScore for stock-level and category-level modes.

### Deliverables

- [ ] `Scorer::drift_score()`: `sum(|actual_pct - target_pct|^p)` over holdings or categories
- [ ] Support `--mode=stock` and `--mode=category`
- [ ] Configurable exponent `p` (default 2)

### Acceptance

- Engine computes and prints DriftScore for current portfolio state.

---

## Feature 4: Tax Score & Lot Selection

**Goal:** Compute TaxScore; implement FIFO and Min-Tax lot selection.

### Deliverables

- [ ] `LotSelector`: FIFO (oldest first) and Min-Tax (prefer LT over ST, losses over gains)
- [ ] `Scorer::tax_score()`: ST gains (high weight), LT gains (medium), TLH (negative)
- [ ] Specific identification: trades reference concrete lot IDs
- [ ] Configurable tax weights

### Acceptance

- Given a sell candidate, engine selects lots (FIFO or Min-Tax) and computes tax impact.

---

## Feature 5: Transaction Score & Min Trade Size

**Goal:** Add transaction costs and minimum trade threshold.

### Deliverables

- [ ] `Scorer::transaction_score()`: fixed fee per trade + variable % of trade value
- [ ] Minimum trade size filter: reject candidates below threshold
- [ ] Configurable: `fixed_fee`, `variable_pct`, `min_trade_usd`

### Acceptance

- Total Score includes transaction cost; small trades are rejected.

---

## Feature 6: Wash Sale & Proxy Mapping

**Goal:** Enforce wash sale constraint; support TLH via proxy mapping.

### Deliverables

- [ ] `WashSaleChecker`: 30-day rule (no buy of X within 30 days of selling X)
- [ ] `proxy_mapping` table: ticker → proxy_ticker
- [ ] Selling X and buying proxy of X is allowed (TLH)
- [ ] Reject any candidate that violates wash sale

### Acceptance

- Engine rejects trades that trigger wash sale; allows sell X + buy proxy(X).

---

## Feature 7: Optimizer Loop

**Goal:** Random-restart hill climbing that finds improving trades, supports partial lot sells.

### Algorithm: Random Restart Hill Climbing

1. **Hill climb:** From current state, generate candidate moves (sell/buy). Accept first move that decreases Total Score and satisfies constraints. Repeat.
2. **Stall detection:** After **N** consecutive iterations with no improving move, consider current run stuck.
3. **Random restart:** Perturb state (e.g., drop a random trade, shuffle candidate order) and resume hill climb.
4. **Termination:** Stop after **K** restarts with no improvement over global best.

### Parameters

| Param | Value | Rationale |
|-------|-------|-----------|
| **N** | 25 | Iterations without improvement before restart. Portfolio search space is moderate (~10–50 lots); 25 failed neighbor checks suggests local optimum. |
| **K** | 5 | Random restarts before giving up. Balances exploration vs runtime, 5 restarts usually sufficient for portfolio-sized problems. |

### Broken Lots (Partial Sells)

- [ ] Candidate generation includes **partial lot sells**: e.g., sell 30 of 100 shares in a lot.
- [ ] Partial sell splits lot: remaining shares stay as a lot; sold portion creates a new disposition for tax tracking.
- [ ] Granularity: consider sell amounts at reasonable steps (e.g., 1 share, or 1% of lot) to limit search space.

### Deliverables

- [ ] Hill climbing loop: generate candidates, accept improving moves, enforce constraints
- [ ] Random restart: perturb state when stalled for N iterations
- [ ] Stop after K restarts with no improvement over global best
- [ ] Broken lots: partial lot sells as valid candidates; lot-split logic
- [ ] Log primary driver per trade: `drift_reduction`, `tax_harvest`, `fee_minimization`
- [ ] Configurable N, K (defaults: N=25, K=5)

### Acceptance

- Engine outputs ordered list of recommended trades with Total Score before/after.
- Partial lot sells appear in recommendations when beneficial.

---

## Feature 8: Report & Execute CLI

**Goal:** `--report` prints recommendations; `--execute` applies to DB.

### Deliverables

- [ ] `rebalance --report --db path`: print recommendations, no DB writes
- [ ] `rebalance --execute --db path [--confirm]`: apply trades, update `lots`, log to `trades`
- [ ] Before vs After report: Total Score, drift, tax, transaction breakdown
- [ ] Optional `--confirm` for interactive approval before execute

### Acceptance

- `--report` shows recommendations; `--execute` updates SQLite and logs trades.

---

## Feature 9: Example Test Case & Validation

**Goal:** Validate entire flow against source-of-truth example.

### Test Case

| Holding | Category | Actual | Target | Unrealized |
|---------|----------|--------|--------|------------|
| Stock A | Tech | 40% | 25% | $5k ST gain |
| Stock B | Tech | 10% | 15% | $1k loss |
| Total | — | $100k | — | — |

**Expected:** Sell Stock B (harvest $1k loss), sell enough Stock A to reduce Tech drift; use loss to offset gains. Primary drivers: `tax_harvest`, `drift_reduction`.

### Deliverables

- [ ] Seed script or fixture to populate DB with test case
- [ ] Automated test: run optimizer, assert recommendations match expected logic
- [ ] Document test case in README as source of truth

### Acceptance

- Test passes; engine behavior matches expected logic for Stock A/B scenario.

---

## Feature Summary

| Feature | Description | Key Output |
|--------|---------|------------|
| 1 | Foundation | Load portfolio from DB |
| 2 | Yahoo Prices | Live prices for all tickers |
| 3 | Drift Score | DriftScore by stock/category |
| 4 | Tax & Lots | TaxScore, FIFO/Min-Tax |
| 5 | Transaction | TransactionScore, min trade size |
| 6 | Wash Sale | Constraint + proxy mapping |
| 7 | Optimizer | Recommended trade set |
| 8 | Report/Execute | CLI with --report, --execute |
| 9 | Test Case | Source-of-truth validation |

---

## CLI Reference

```
rebalance --db <path> [--report | --execute] [--mode=stock|category] [--confirm]
```

- `--db`: Path to SQLite portfolio DB (required)
- `--report`: Compute and print recommendations (default)
- `--execute`: Apply trades to DB
- `--mode`: `stock` (per-holding targets) or `category` (per-category targets)
- `--confirm`: Interactive approval before execute
