#include <iostream>
#include <vector>
#include <cmath>
#include <random>
#include <algorithm>
#include <numeric>
#include <iomanip>
#include <memory>
#include <string>

// ======================================================================================
// Project Anti-Risk: AVP Level Counterparty Credit Risk (CCR) Engine
// ======================================================================================
//
// [JD MAPPING: "CCR - IMM Models", "Monte Carlo Simulation", "Derivatives Pricing"]
// This engine demonstrates a simplified Internal Model Method (IMM) approach for calculating
// regulatory capital and CVA.
//
// [JD MAPPING: "SR 11/7", "Model Validation"]
// Code is structured to be modular (OOP) to facilitate independent validation of 
// components (Model, Product, Engine).
//
// ======================================================================================

// Constants
const double PI = 3.14159265358979323846;

// --------------------------------------------------------------------------------------
// [JD MAPPING: "Numerical Analysis"]
// Helper: Cumulative Normal Distribution
// --------------------------------------------------------------------------------------
double norm_cdf(double x) {
    return 0.5 * std::erfc(-x * M_SQRT1_2);
}

// Helper: Standard Normal PDF (for Greeks)
double norm_pdf(double x) {
    return (1.0 / std::sqrt(2.0 * PI)) * std::exp(-0.5 * x * x);
}

// ======================================================================================
// Class: MarketEnvironment
// [JD MAPPING: "Risk Factor Modelling"]
// Represents the state of the market (Interest Rates, Equities).
// ======================================================================================
struct MarketEnvironment {
    double r;       // Risk-free rate (Domestic)
    double sigma;   // Volatility
    double S0;      // Spot Price
    double mu;      // Real-world drift (for PFE simulation)
};

// ======================================================================================
// Abstract Base Class: Trade
// [JD MAPPING: "Derivatives Pricing", "Greeks"]
// Polymorphic interface for any financial instrument.
// ======================================================================================
class Trade {
public:
    virtual ~Trade() = default;
    virtual double price(double S, double t) const = 0;
    virtual double delta(double S, double t) const = 0; // [JD: Greeks]
    virtual std::string name() const = 0;
};

// ======================================================================================
// Class: EuropeanCall
// Concrete implementation of a specific product.
// ======================================================================================
class EuropeanCall : public Trade {
private:
    double K; // Strike
    double T; // Maturity
    const MarketEnvironment& env; // Reference to market data

public:
    EuropeanCall(double strike, double maturity, const MarketEnvironment& market)
        : K(strike), T(maturity), env(market) {}

    std::string name() const override { return "European Call"; }

    // [JD MAPPING: "Derivatives Pricing"]
    // Black-Scholes Price
    double price(double S, double t) const override {
        double T_rem = T - t;
        if (T_rem <= 0.0) return std::max(0.0, S - K);

        double d1 = (std::log(S / K) + (env.r + 0.5 * env.sigma * env.sigma) * T_rem) / (env.sigma * std::sqrt(T_rem));
        double d2 = d1 - env.sigma * std::sqrt(T_rem);

        return S * norm_cdf(d1) - K * std::exp(-env.r * T_rem) * norm_cdf(d2);
    }

    // [JD MAPPING: "Greeks"]
    // Black-Scholes Delta (dS/dS)
    // Critical for hedging and sensitivity analysis.
    double delta(double S, double t) const override {
        double T_rem = T - t;
        if (T_rem <= 0.0) return (S > K) ? 1.0 : 0.0;

        double d1 = (std::log(S / K) + (env.r + 0.5 * env.sigma * env.sigma) * T_rem) / (env.sigma * std::sqrt(T_rem));
        return norm_cdf(d1);
    }
};

// ======================================================================================
// Class: Counterparty
// [JD MAPPING: "Exposure / Collateral Modelling"]
// Holds credit terms and collateral agreements (CSA).
// ======================================================================================
struct Counterparty {
    std::string name;
    double pd;              // Probability of Default (annual)
    double lgd;             // Loss Given Default (e.g., 60%)
    
    // CSA (Credit Support Annex) Terms
    bool has_csa;
    double threshold;       // Unsecured exposure allowed before collateral is called
    double mta;             // Minimum Transfer Amount (ignored for simplicity here)
    
    // [JD MAPPING: "Exposure / Collateral Modelling"]
    // Calculates collateralized exposure.
    // If Exposure > Threshold, we hold collateral = Exposure - Threshold.
    // Net Exposure = Exposure - Collateral = Threshold.
    // (Simplified: assuming 0 margin period of risk and perfect collateral posting)
    double apply_csa(double raw_exposure) const {
        if (!has_csa) return raw_exposure;
        return std::min(raw_exposure, threshold);
    }
};

// ======================================================================================
// Class: CCREngine
// [JD MAPPING: "Monte Carlo Simulation", "PFE", "EPE", "CVA"]
// The core risk engine.
// ======================================================================================
class CCREngine {
private:
    MarketEnvironment env;
    int n_paths;
    int n_steps;
    double T;
    std::vector<std::unique_ptr<Trade>> portfolio;

public:
    CCREngine(MarketEnvironment market, int paths, int steps, double maturity)
        : env(market), n_paths(paths), n_steps(steps), T(maturity) {}

    void add_trade(std::unique_ptr<Trade> trade) {
        portfolio.push_back(std::move(trade));
    }

    // [JD MAPPING: "Monte Carlo Simulation"]
    // Runs the simulation and returns profiles.
    void run(const Counterparty& cpty) {
        double dt = T / n_steps;
        double sqrt_dt = std::sqrt(dt);
        
        // [JD MAPPING: "Risk Factor Modelling"]
        // Real-World Drift for PFE (Risk Management view), NOT Risk-Neutral (Pricing view).
        // In Basel terms, we often use calibrated historical drifts for PFE.
        double drift_part = (env.mu - 0.5 * env.sigma * env.sigma) * dt;

        std::mt19937 rng(42);
        std::normal_distribution<double> dist(0.0, 1.0);

        // Storage for profiles
        std::vector<double> EPE(n_steps + 1, 0.0);
        std::vector<double> PFE(n_steps + 1, 0.0);
        std::vector<double> EE_profile(n_steps + 1, 0.0); // Expected Exposure (same as EPE for positive values)

        // Store all exposures for PFE quantile calculation
        std::vector<std::vector<double>> all_exposures(n_steps + 1, std::vector<double>(n_paths));

        std::cout << "Running Simulation for Counterparty: " << cpty.name << "...\n";
        std::cout << "CSA Active: " << (cpty.has_csa ? "Yes" : "No") << "\n";

        for (int i = 0; i < n_paths; ++i) {
            double S = env.S0;
            
            // t=0
            double port_val = 0.0;
            for (const auto& trade : portfolio) port_val += trade->price(S, 0.0);
            
            double exposure = std::max(port_val, 0.0);
            exposure = cpty.apply_csa(exposure); // Apply Collateral
            all_exposures[0][i] = exposure;

            for (int step = 1; step <= n_steps; ++step) {
                double Z = dist(rng);
                S *= std::exp(drift_part + env.sigma * sqrt_dt * Z);
                
                double t = step * dt;
                port_val = 0.0;
                for (const auto& trade : portfolio) port_val += trade->price(S, t);

                exposure = std::max(port_val, 0.0);
                exposure = cpty.apply_csa(exposure); // Apply Collateral
                all_exposures[step][i] = exposure;
            }
        }

        // [JD MAPPING: "EPE", "PFE"]
        // Aggregation
        int pfe_idx = static_cast<int>(n_paths * 0.99); // 99% Confidence
        if (pfe_idx >= n_paths) pfe_idx = n_paths - 1;

        double CVA = 0.0; // [JD MAPPING: "CVA"]

        for (int step = 0; step <= n_steps; ++step) {
            std::vector<double>& step_exps = all_exposures[step];
            
            // EPE
            double sum = std::accumulate(step_exps.begin(), step_exps.end(), 0.0);
            EPE[step] = sum / n_paths;

            // PFE (Sort for quantile)
            std::nth_element(step_exps.begin(), step_exps.begin() + pfe_idx, step_exps.end());
            PFE[step] = step_exps[pfe_idx];

            // [JD MAPPING: "CVA"]
            // Simplified CVA = LGD * Sum( Discounted_EPE * PD_marginal )
            // Assuming flat PD and constant discount for simplicity
            if (step > 0) {
                double t = step * dt;
                double df = std::exp(-env.r * t); // Discount Factor
                double marginal_pd = cpty.pd * dt; // Approx prob of default in this step
                // Using trapezoidal rule or just current EPE for simplicity
                CVA += cpty.lgd * df * EPE[step] * marginal_pd;
            }
        }

        print_results(EPE, PFE, CVA);
    }

    void print_results(const std::vector<double>& EPE, const std::vector<double>& PFE, double CVA) {
        std::cout << "\n--- Risk Metrics Report ---\n";
        std::cout << "CVA Charge: $" << std::fixed << std::setprecision(4) << CVA << "\n";
        std::cout << "\n--- Exposure Profiles (Sampled) ---\n";
        std::cout << std::setw(10) << "Step" << std::setw(15) << "EPE" << std::setw(15) << "PFE (99%)" << "\n";
        std::cout << std::string(40, '-') << "\n";
        
        for (int t = 0; t <= n_steps; t += 20) {
            std::cout << std::setw(10) << t 
                      << std::setw(15) << EPE[t] 
                      << std::setw(15) << PFE[t] << "\n";
        }
        // Last step
        if (n_steps % 20 != 0) {
             std::cout << std::setw(10) << n_steps 
                      << std::setw(15) << EPE[n_steps] 
                      << std::setw(15) << PFE[n_steps] << "\n";
        }
        std::cout << "----------------------------------------\n";
    }
};

int main() {
    // 1. Define Market
    MarketEnvironment market;
    market.S0 = 100.0;
    // market.K = 100.0; // Not used in env, but conceptually part of trade
    market.r = 0.05;
    market.sigma = 0.20;
    market.mu = 0.08; // Real-world drift

    // 2. Define Counterparties
    // [JD MAPPING: "Stress Testing/Scenarios Modelling"]
    // We compare a risky counterparty vs a collateralized one.
    
    Counterparty risky_cpty;
    risky_cpty.name = "Hedge Fund A (Unsecured)";
    risky_cpty.pd = 0.02; // 2% default prob
    risky_cpty.lgd = 0.60; // 60% loss given default
    risky_cpty.has_csa = false;

    Counterparty safe_cpty;
    safe_cpty.name = "Bank B (Collateralized)";
    safe_cpty.pd = 0.02;
    safe_cpty.lgd = 0.60;
    safe_cpty.has_csa = true;
    safe_cpty.threshold = 15.0; // Collateral posted if exposure > 15

    // 3. Setup Engine
    int n_paths = 5000; // Reduced for speed in demo
    int n_steps = 252;
    double T = 1.0;

    CCREngine engine(market, n_paths, n_steps, T);
    
    // Add a Trade
    engine.add_trade(std::make_unique<EuropeanCall>(100.0, 1.0, market));

    // 4. Run Analysis
    std::cout << "========================================\n";
    std::cout << "      AVP CCR MODELING ENGINE       \n";
    std::cout << "========================================\n\n";

    // Scenario 1: Unsecured
    engine.run(risky_cpty);

    std::cout << "\n\n";

    // Scenario 2: Collateralized
    // [JD MAPPING: "Exposure / Collateral Modelling"]
    // Notice how PFE is capped/reduced by the threshold.
    engine.run(safe_cpty);

    return 0;
}
