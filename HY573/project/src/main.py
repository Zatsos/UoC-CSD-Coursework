# src/main.py
# Regularized Least Squares (OLS / Ridge / Lasso) on Heart Disease (Cleveland)
# Comparison: tuning alpha by (1) neg_mean_squared_error vs (2) ROC-AUC-from-regressor-scores
# Extensions: regularization paths + Lasso stability selection (using ROC-AUC-tuned Lasso)

import os
import numpy as np
import pandas as pd

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

from sklearn.model_selection import train_test_split, GridSearchCV, StratifiedKFold
from sklearn.pipeline import Pipeline
from sklearn.compose import ColumnTransformer
from sklearn.preprocessing import StandardScaler, OneHotEncoder
from sklearn.impute import SimpleImputer
from sklearn.linear_model import LinearRegression, Ridge, Lasso
from sklearn.metrics import (
    mean_squared_error, accuracy_score, f1_score, roc_auc_score,
    confusion_matrix, ConfusionMatrixDisplay, RocCurveDisplay
)

# ----------------------------
# Config
# ----------------------------
PROJECT_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
DATA_PATH = os.path.join(PROJECT_ROOT, "data", "heart_disease", "processed.cleveland.data")

RESULTS_DIR = os.path.join(PROJECT_ROOT, "results")
FIG_DIR = os.path.join(RESULTS_DIR, "figures")
os.makedirs(FIG_DIR, exist_ok=True)

RANDOM_STATE = 42

COLS = [
    "age", "sex", "cp", "trestbps", "chol", "fbs", "restecg",
    "thalach", "exang", "oldpeak", "slope", "ca", "thal", "num"
]

CATEGORICAL = ["sex", "cp", "fbs", "restecg", "exang", "slope", "ca", "thal"]
NUMERICAL = ["age", "trestbps", "chol", "thalach", "oldpeak"]

ALPHAS = 10 ** np.linspace(-4, 2, 40)

N_BOOTSTRAPS = 50
NZ_THRESH = 1e-8


# ----------------------------
# Helpers
# ----------------------------
def safe_name(s: str) -> str:
    return "".join(ch if ch.isalnum() or ch in "._-" else "_" for ch in s)


def load_data(path: str) -> pd.DataFrame:
    if not os.path.exists(path):
        raise FileNotFoundError(
            f"Dataset not found:\n{path}\nPut processed.cleveland.data in data/heart_disease/"
        )
    df = pd.read_csv(path, header=None, names=COLS)
    df = df.replace("?", np.nan)
    for c in df.columns:
        df[c] = pd.to_numeric(df[c], errors="coerce")
    return df


def build_preprocessor() -> ColumnTransformer:
    num_pipe = Pipeline(steps=[
        ("imputer", SimpleImputer(strategy="median")),
        ("scaler", StandardScaler()),
    ])
    cat_pipe = Pipeline(steps=[
        ("imputer", SimpleImputer(strategy="most_frequent")),
        ("onehot", OneHotEncoder(handle_unknown="ignore")),
    ])
    return ColumnTransformer(
        transformers=[
            ("num", num_pipe, NUMERICAL),
            ("cat", cat_pipe, CATEGORICAL),
        ],
        remainder="drop"
    )


def get_feature_names(preprocessor: ColumnTransformer) -> np.ndarray:
    return preprocessor.get_feature_names_out()


def clip01(scores: np.ndarray) -> np.ndarray:
    return np.clip(scores, 0.0, 1.0)


def to_labels(scores01: np.ndarray, threshold: float = 0.5) -> np.ndarray:
    return (scores01 >= threshold).astype(int)


def evaluate(name: str, y_true: np.ndarray, raw_scores: np.ndarray, threshold: float = 0.5,
             save_plots: bool = False, plot_prefix: str = "") -> dict:
    scores01 = clip01(raw_scores)
    y_pred = to_labels(scores01, threshold)

    mse = mean_squared_error(y_true, scores01)
    acc = accuracy_score(y_true, y_pred)
    f1 = f1_score(y_true, y_pred)
    auc = roc_auc_score(y_true, raw_scores)

    if save_plots:
        # Confusion matrix
        cm = confusion_matrix(y_true, y_pred)
        ConfusionMatrixDisplay(confusion_matrix=cm).plot()
        plt.title(f"Confusion Matrix - {name}")
        plt.tight_layout()
        plt.savefig(os.path.join(FIG_DIR, f"{plot_prefix}confusion_{safe_name(name)}.png"))
        plt.close()

        # ROC curve
        RocCurveDisplay.from_predictions(y_true, raw_scores)
        plt.title(f"ROC Curve - {name}")
        plt.tight_layout()
        plt.savefig(os.path.join(FIG_DIR, f"{plot_prefix}roc_{safe_name(name)}.png"))
        plt.close()

    return {"model": name, "mse": mse, "accuracy": acc, "f1": f1, "roc_auc": auc}


def reg_auc_scorer(estimator, X, y):
    scores = estimator.predict(X)
    if len(np.unique(y)) < 2:
        return np.nan
    return roc_auc_score(y, scores)


def plot_topk_paths(alphas, coefs_matrix, feature_names, title, outpath, k=15):
    max_abs = np.max(np.abs(coefs_matrix), axis=0)
    top_idx = np.argsort(-max_abs)[:k]

    plt.figure()
    for j in top_idx:
        plt.semilogx(alphas, coefs_matrix[:, j], label=feature_names[j])
    plt.gca().invert_xaxis()
    plt.xlabel("alpha (regularization strength)")
    plt.ylabel("coefficient value")
    plt.title(title)
    plt.legend(fontsize=7, ncol=2)
    plt.tight_layout()
    plt.savefig(outpath)
    plt.close()


def bootstrap_indices(n: int, rng: np.random.Generator) -> np.ndarray:
    return rng.integers(0, n, size=n)


def tune_and_eval(model_name: str, pipe: Pipeline, param_grid: dict, X_train, y_train, X_test, y_test, cv):
    """
    Runs two GridSearchCV:
      A) scoring = neg_mean_squared_error
      B) scoring = reg_auc_scorer
    Evaluates both selected models on the SAME test split.
    """
    # A) tune by neg MSE (least-squares native)
    gs_mse = GridSearchCV(
        pipe,
        param_grid=param_grid,
        scoring="neg_mean_squared_error",
        cv=cv,
        n_jobs=-1
    )
    gs_mse.fit(X_train, y_train)
    best_mse = gs_mse.best_estimator_
    best_mse_alpha = gs_mse.best_params_.get("model__alpha", None)

    # B) tune by ROC-AUC computed from regressor predict()
    gs_auc = GridSearchCV(
        pipe,
        param_grid=param_grid,
        scoring=reg_auc_scorer,
        cv=cv,
        n_jobs=-1
    )
    gs_auc.fit(X_train, y_train)
    best_auc = gs_auc.best_estimator_
    best_auc_alpha = gs_auc.best_params_.get("model__alpha", None)

    # Evaluate on test
    m1 = evaluate(
        f"{model_name} tuned-by-MSE alpha={best_mse_alpha:.4g}",
        y_test,
        best_mse.predict(X_test),
        save_plots=False
    )
    m2 = evaluate(
        f"{model_name} tuned-by-AUC alpha={best_auc_alpha:.4g}",
        y_test,
        best_auc.predict(X_test),
        save_plots=False
    )

    return {
        "best_mse_alpha": float(best_mse_alpha),
        "best_auc_alpha": float(best_auc_alpha),
        "gs_mse": gs_mse,
        "gs_auc": gs_auc,
        "best_mse_model": best_mse,
        "best_auc_model": best_auc,
        "test_metrics_mse_tuned": m1,
        "test_metrics_auc_tuned": m2
    }


# ----------------------------
# Main
# ----------------------------
def main():
    df = load_data(DATA_PATH)

    # Binary target: disease present if num > 0
    y = (df["num"] > 0).astype(int).to_numpy()
    X = df[NUMERICAL + CATEGORICAL]

    X_train, X_test, y_train, y_test = train_test_split(
        X, y, test_size=0.2, stratify=y, random_state=RANDOM_STATE
    )

    pre = build_preprocessor()
    cv = StratifiedKFold(n_splits=5, shuffle=True, random_state=RANDOM_STATE)

    # ----------------------------
    # Baseline OLS (no alpha)
    # ----------------------------
    ols = Pipeline(steps=[("pre", pre), ("model", LinearRegression())])
    ols.fit(X_train, y_train)

    baseline = evaluate(
        "OLS (squared loss baseline)",
        y_test,
        ols.predict(X_test),
        save_plots=True,
        plot_prefix="baseline_"
    )

    # ----------------------------
    # Ridge compare tuning criteria
    # ----------------------------
    ridge_pipe = Pipeline(steps=[("pre", pre), ("model", Ridge())])
    ridge_out = tune_and_eval(
        "Ridge (L2)",
        ridge_pipe,
        {"model__alpha": ALPHAS},
        X_train, y_train, X_test, y_test, cv
    )

    # ----------------------------
    # Lasso compare tuning criteria
    # ----------------------------
    lasso_pipe = Pipeline(steps=[("pre", pre), ("model", Lasso(max_iter=20000))])
    lasso_out = tune_and_eval(
        "Lasso (L1)",
        lasso_pipe,
        {"model__alpha": ALPHAS},
        X_train, y_train, X_test, y_test, cv
    )

    # ----------------------------
    # Save comparison table
    # ----------------------------
    rows = []
    rows.append({"tuning": "baseline", **baseline})

    rows.append({"tuning": "mse_tuned", **ridge_out["test_metrics_mse_tuned"]})
    rows.append({"tuning": "auc_tuned", **ridge_out["test_metrics_auc_tuned"]})
    rows.append({"tuning": "mse_tuned", **lasso_out["test_metrics_mse_tuned"]})
    rows.append({"tuning": "auc_tuned", **lasso_out["test_metrics_auc_tuned"]})

    comp_df = pd.DataFrame(rows)
    os.makedirs(RESULTS_DIR, exist_ok=True)
    comp_path = os.path.join(RESULTS_DIR, "metrics_tuning_comparison.csv")
    comp_df.to_csv(comp_path, index=False)

    print("\n=== Baseline (OLS) ===")
    print(pd.DataFrame([baseline]).to_string(index=False))

    print("\n=== Ridge best alpha ===")
    print("  tuned by neg-MSE:", ridge_out["best_mse_alpha"])
    print("  tuned by ROC-AUC:", ridge_out["best_auc_alpha"])

    print("\n=== Lasso best alpha ===")
    print("  tuned by neg-MSE:", lasso_out["best_mse_alpha"])
    print("  tuned by ROC-AUC:", lasso_out["best_auc_alpha"])

    print("\n=== Test metrics (comparison) ===")
    print(comp_df.to_string(index=False))
    print("\nSaved:", comp_path)

    # ----------------------------
    # Pick ONE “main” model family for the rest of the report:
    # Use the AUC-tuned versions (what you asked for).
    # We'll continue extensions using AUC-tuned Ridge/Lasso.
    # ----------------------------
    best_ridge_auc = ridge_out["best_auc_model"]
    best_lasso_auc = lasso_out["best_auc_model"]

    # Save plots for these final chosen models
    _ = evaluate(
        f"Ridge (L2) FINAL tuned-by-AUC alpha={ridge_out['best_auc_alpha']:.4g}",
        y_test,
        best_ridge_auc.predict(X_test),
        save_plots=True,
        plot_prefix="final_"
    )
    _ = evaluate(
        f"Lasso (L1) FINAL tuned-by-AUC alpha={lasso_out['best_auc_alpha']:.4g}",
        y_test,
        best_lasso_auc.predict(X_test),
        save_plots=True,
        plot_prefix="final_"
    )

    # ----------------------------
    # Extension A: Regularization paths (using transformed train matrix)
    # ----------------------------
    pre_fit = build_preprocessor()
    Xtr = pre_fit.fit_transform(X_train, y_train)
    feature_names = get_feature_names(pre_fit)

    ridge_coefs, lasso_coefs = [], []
    for a in ALPHAS:
        r = Ridge(alpha=a).fit(Xtr, y_train)
        ridge_coefs.append(r.coef_.ravel())

        l = Lasso(alpha=a, max_iter=20000).fit(Xtr, y_train)
        lasso_coefs.append(l.coef_.ravel())

    ridge_coefs = np.vstack(ridge_coefs)
    lasso_coefs = np.vstack(lasso_coefs)

    plot_topk_paths(ALPHAS, ridge_coefs, feature_names,
                    "Ridge (L2) Regularization Path (Top 15)",
                    os.path.join(FIG_DIR, "ridge_path_top15.png"), k=15)
    plot_topk_paths(ALPHAS, lasso_coefs, feature_names,
                    "Lasso (L1) Regularization Path (Top 15)",
                    os.path.join(FIG_DIR, "lasso_path_top15.png"), k=15)

    # CV curves: show BOTH tuning objectives on one plot (for Ridge and Lasso)
    def plot_cv_curves(gs_mse, gs_auc, title, outname):
        alphas = np.array(gs_mse.cv_results_["param_model__alpha"], dtype=float)
        mse_scores = np.array(gs_mse.cv_results_["mean_test_score"], dtype=float)   # neg MSE
        auc_scores = np.array(gs_auc.cv_results_["mean_test_score"], dtype=float)   # AUC

        # Sort by alpha for smooth lines
        order = np.argsort(alphas)
        alphas = alphas[order]
        mse_scores = mse_scores[order]
        auc_scores = auc_scores[order]

        plt.figure()
        plt.semilogx(alphas, mse_scores, marker="o", label="CV neg-MSE (higher=better)")
        plt.semilogx(alphas, auc_scores, marker="o", label="CV ROC-AUC (higher=better)")
        plt.gca().invert_xaxis()
        plt.xlabel("alpha (regularization strength)")
        plt.ylabel("CV score")
        plt.title(title)
        plt.legend()
        plt.tight_layout()
        plt.savefig(os.path.join(FIG_DIR, outname))
        plt.close()

    plot_cv_curves(ridge_out["gs_mse"], ridge_out["gs_auc"],
                   "Ridge: CV neg-MSE vs CV ROC-AUC", "ridge_cv_mse_vs_auc.png")
    plot_cv_curves(lasso_out["gs_mse"], lasso_out["gs_auc"],
                   "Lasso: CV neg-MSE vs CV ROC-AUC", "lasso_cv_mse_vs_auc.png")

    # ----------------------------
    # Extension B: Stability selection (use AUC-tuned Lasso alpha)
    # ----------------------------
    best_lasso_alpha_auc = lasso_out["best_auc_alpha"]
    rng = np.random.default_rng(RANDOM_STATE)

    selected_counts = np.zeros(Xtr.shape[1], dtype=int)
    n = Xtr.shape[0]

    for _ in range(N_BOOTSTRAPS):
        idx = bootstrap_indices(n, rng)
        Xb = Xtr[idx]
        yb = y_train[idx]

        l = Lasso(alpha=best_lasso_alpha_auc, max_iter=20000).fit(Xb, yb)
        selected_counts += (np.abs(l.coef_.ravel()) > NZ_THRESH).astype(int)

    freqs = selected_counts / N_BOOTSTRAPS
    stability_df = pd.DataFrame({"feature": feature_names, "selection_freq": freqs})
    stability_df = stability_df.sort_values("selection_freq", ascending=False)

    stab_path = os.path.join(RESULTS_DIR, "lasso_stability_selection.csv")
    stability_df.to_csv(stab_path, index=False)

    topk = 20
    top = stability_df.head(topk).iloc[::-1]
    plt.figure()
    plt.barh(top["feature"], top["selection_freq"])
    plt.xlabel("Selection frequency (fraction of bootstraps)")
    plt.title(f"Lasso Stability Selection (Top {topk})")
    plt.tight_layout()
    plt.savefig(os.path.join(FIG_DIR, "lasso_stability_top20.png"))
    plt.close()

    # Sparsity on full train for AUC-tuned alpha
    l_final = Lasso(alpha=best_lasso_alpha_auc, max_iter=20000).fit(Xtr, y_train)
    nnz = int(np.sum(np.abs(l_final.coef_.ravel()) > NZ_THRESH))

    print("\n=== Lasso stability selection (AUC-tuned) ===")
    print("AUC-tuned alpha:", best_lasso_alpha_auc)
    print("Non-zero coefficients on full train:", nnz)
    print("\nTop 10 stable features:")
    print(stability_df.head(10).to_string(index=False))

    print("\nSaved figures to:", FIG_DIR)
    print("Saved stability CSV:", stab_path)


if __name__ == "__main__":
    main()
