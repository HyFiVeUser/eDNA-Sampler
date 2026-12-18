# 🪴 Branching Strategy Documentation

This document describes the branching model used in this repository. It is designed to ensure a clean, maintainable, and traceable development workflow that supports parallel feature development, stable releases, and controlled hotfix deployment.

---

## 🌿 Branch Overview

| Branch | Description |
|--------|--------------|
| **`main`** | The production-ready branch. Only code that has been fully tested is merged here. |
| **`develop`** | The integration branch for new features. All feature branches merge here after completion and review. |
| **`[issue_id]-[feature_name]`** | Temporary branches used for feature or issue development. Each corresponds to a specific tracked issue or feature request. |
| **`[issue_id]-hotfix-[hotfix-name]`** | Temporary branches used to patch critical issues found in production. These branches are created directly from `main`. |

```mermaid
flowchart TB
  %% Nodes
  M["main"]
  D["develop"]
  F["[issue_id]-[feature_name]"]
  H["[issue_id]-hotfix-[hotfix-name]"]

  %% Bidirectional feature <-> develop
  F -->|merge back | D
  D -->|branch off | F

  %% develop -> main (MR-only)
  D -->|Merge Request only| M

  %% Bidirectional hotfix -> main (MR-only)
  H -->|Merge Request only| M
  M -->|branch off| H

  %% main -> pipeline -> develop (pipeline creates MR to merge main into develop)
  M -->|MR created automatically by pipeline| D



  %% Link styles (indices correspond to edges above in order)
  linkStyle 0 stroke:#2ecc71,stroke-width:3
  linkStyle 1 stroke:#2ecc71,stroke-width:3
  linkStyle 2 stroke:#e74c3c,stroke-width:3,stroke-dasharray:6 4
  linkStyle 3 stroke:#e74c3c,stroke-width:3,stroke-dasharray:6 4
  linkStyle 4 stroke:#2ecc71,stroke-width:3
  linkStyle 5 stroke:#1e90ff,stroke-width:3,stroke-dasharray:6 4

  classDef branchNode fill:#ffffff,stroke:#111,stroke-width:1px,rx:6,ry:6
  class F,D,M,H branchNode
  class P fill:#f8f9fa,stroke:#111,stroke-width:1px,rx:6,ry:6
```


---

## 🔁 Branching Flow

### 1. Feature Development
- **Branch off from:** `develop`  
- **Branch name pattern:**  
  ```
  [issue_id]-[feature_name]
  ```
- **Example:**  
  ```
  142-add-user-profile
  ```
- **Merge back to:** `develop`
- **Merge method:** Regular merge or Merge Request (MR) after code review

---

### 2. Integration and Release Preparation
- **Primary integration branch:** `develop`
- **Merge to `main`:**  
  - Performed **only via Merge Request (MR)**
  - Ensure code is tested and ready for release
- **Purpose:** Prepare stable release versions from accumulated features.


---

### 3. Hotfix Workflow
- **Branch off from:** `main`  
- **Branch name pattern:**  
  ```
  [issue_id]-hotfix-[hotfix-name]
  ```
- **Example:**  
  ```
  230-hotfix-login-error
  ```
- **Merge method:** Merge Request (MR) only
  - Merged back into both:
    - `main` → for immediate production release
    - `main` → `develop` via automatically generated MR to sync fixes back

---

## 🧭 Summary of Merge Rules

| Source Branch | Target Branch | Merge Type | Notes |
|----------------|----------------|-------------|--------|
| `feature/*` | `develop` | Direct / MR | After feature completion |
| `develop` | `main` | **MR only** | For release |
| `main` | `develop` | **Automated MR** | Keeps development branch up to date |
| `hotfix/*` | `main` | **MR only** | Emergency fixes only |
| `main` | `hotfix/*` | Branch off | For production issues |

---

## ✅ Best Practices

- **Always name branches** using the issue ID for traceability.  
- **Ensure hotfixes** are merged into both `main` and `develop` via the pipeline.
