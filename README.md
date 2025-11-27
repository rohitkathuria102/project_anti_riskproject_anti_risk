# Project Anti-Risk: AVP CCR Modeler Edition

A high-performance C++ engine designed to demonstrate the core competencies required for an **AVP Quantitative Analytics CCR Modeler** role.

## Job Description Mapping

This project is explicitly designed to showcase your skills against the JD requirements.

| JD Requirement | Implementation in Code | Concept Explanation |
| :--- | :--- | :--- |
| **CCR - IMM Models** | `CCREngine` class | The simulation engine represents an Internal Model Method (IMM) approach, calculating EPE profiles for capital. |
| **Monte Carlo Simulation** | `CCREngine::run` | Uses Geometric Brownian Motion (GBM) to simulate 5,000+ market paths. |
| **Derivatives Pricing** | `EuropeanCall::price` | Implements Black-Scholes pricing at every simulation node. |
| **Greeks** | `EuropeanCall::delta` | Calculates Delta ($\frac{\partial V}{\partial S}$), essential for hedging and sensitivity analysis. |
| **PFE (Potential Future Exposure)** | `PFE` Vector | Calculates the 99% confidence worst-case exposure profile. |
| **EPE (Expected Positive Exposure)** | `EPE` Vector | Calculates the average exposure profile used for CVA. |
| **CVA (Credit Valuation Adjustment)** | `CVA` Variable | Computes the dollar cost of counterparty risk: $LGD \times \sum (EPE \times PD)$. |
| **Exposure / Collateral Modelling** | `Counterparty::apply_csa` | Implements a CSA (Credit Support Annex) with a Threshold, showing how collateral mitigates risk. |
| **Model Development** | OOP Structure | Uses `Trade` (Abstract), `EuropeanCall` (Concrete), and `Engine` classes to show professional software design. |

## Theory Guide for Interviews

### 1. What is CCR (Counterparty Credit Risk)?
It's the risk that the person you did a trade with (the counterparty) defaults before the trade settles. Unlike a loan where the amount is fixed, in derivatives, the amount you lose **changes with the market**.

### 2. IMM (Internal Model Method) vs. SA-CCR
*   **IMM**: The bank uses its own complex Monte Carlo models (like this project) to calculate exposure. Requires regulatory approval (SR 11/7).
*   **SA-CCR**: Standardized Approach. A formula-based method given by regulators (Basel). It's simpler but often results in higher capital charges.

### 3. PFE vs. EPE
*   **PFE (99%)**: "How bad could it get?" Used for **Capital** (how much money the bank needs to hold in reserve) and **Credit Limits** (can we trade more with them?).
*   **EPE (Mean)**: "What's the average?" Used for **Pricing** (CVA) and general risk measurement.

### 4. CVA (Credit Valuation Adjustment)
The market price of counterparty risk.
$$CVA \approx LGD \times \int_0^T EPE(t) \times dPD(t)$$
If you trade with a risky client, you charge them an extra fee (the CVA charge) upfront.

### 5. Collateral (CSA)
Most banks sign a **CSA (Credit Support Annex)**.
*   **Threshold**: If exposure > $10M, the counterparty must post cash collateral to bring net exposure down.
*   **Effect**: This "caps" your PFE. You will see in the code output that the "Collateralized" PFE flattens out, while "Unsecured" PFE keeps growing.

## How to Build and Run

```bash
g++ -std=c++17 -O3 main.cpp -o anti_risk
./anti_risk
```

## Output Interpretation

You will see two reports:
1.  **Unsecured**: High PFE, High CVA.
2.  **Collateralized**: Lower PFE (capped at Threshold), Lower CVA.

This demonstrates your ability to model risk mitigation techniques.
