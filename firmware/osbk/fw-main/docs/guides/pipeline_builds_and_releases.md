# OSBK Firmware-main CI/CD Pipeline Build And Release Guide

This document explains how our GitLab pipeline builds, publishes, releases and garbage collects the firmware images and creates merge requests automatically. It also covers how to get development builds, ship a tagged release, and maintain cleanup schedules.

---

## TL;DR
- **Dev builds**: A push to `develop` triggeres a dev build. Download from **Packages → Generic Packages → `osbk-fw-main-dev`**. Version is grabbed from git describe.
- **Release**: A a SemVer tag (e.g., `v1.4.0`) on the main branch triggeres a build followed by a gitlab release. Assets appear on the GitLab **Release** page and in **Packages → Generic Packages → `osbk-fw-main`**.
- **Cleanup**: a scheduled pipeline with `CLEANUP_ONLY=1` removes old dev builds via `.gitlab/cleanup_dev_packages.py`.
- **Hotfix sync to develop**: Merging a hotfix directly into main auto-generates a MR from main -> develop. Merge quickly, so branches wont't diverge too far.

---
## Pipeline Overview

**Stages:** `build` → `publish` → `release` → `cleanup` → `sync_main_to_develop` → `rotate_api_token`

### Jobs by Stage
| Stage | Job | What it does | When it runs |
|---|---|---|---|
| build | `check-version-tag` | Validates that a pushed **tag** is SemVer and that the tagged commit is reachable from the default branch. Fails if invalid. | **Tag pipelines only.** Skipped for scheduled pipelines. |
| build | `build-pio` | Sets up Python and PlatformIO, builds the `$PIO_ENV` environment, gathers artifacts into `out/` and `out-zip/`, and writes `version.env` containing `$VERSION` (derived from `git describe`). Produces firmware `.bin`(only app, no other partitions) and `.zip`(all partitions including manifest andflash script) packages. | Always (except scheduled pipelines). |
| publish | `publish-dev` | Publishes build artifacts as **Generic Packages** under `${APP_NAME}-dev` with the version derived from `git describe`. | **Branch `develop` only.** Runs after pio-build|
| publish | `publish-release` | Publishes artifacts as **Generic Packages** under `${APP_NAME}` with the **tag name** as the version. | **Tag pipelines only.** Runs after `check-version-tag` and `build-pio`. |
| release | `create_release` | Creates a GitLab **Release** for the version given by the tag name, using its message as the description, and attaches links to the uploaded artifacts. | **Tag pipelines only.** After `publish-release`. |
| cleanup | `cleanup_dev_packages` | Executes the cleanup script to prune old **dev** packages. Controlled by `CLEANUP_KEEP_DAYS` and `CLEANUP_KEEP_LAST` | **Only** on scheduled pipelines with `CLEANUP_ONLY=1` |
| sync_main_to_develop | `create-mr-main-to-develop` | Automatically creates a Merge Request from `main` → `develop` if `main` is ahead and no MR exists. Requires `$API_TOKEN`. | On **pushes to `main`**. |
| rotate_api_token | `rotate_token` | Rotates the project access token via GitLab API and updates the `API_TOKEN` CI variable. | **Only** on scheduled pipelines with `ROTATE_TOKEN=1`. |

**Artifacts:**  
Build jobs store output in `out/` (and `out-zip/` for intermediate files) and keep artifacts for **2 weeks**.  
`version.env` is exported as a dotenv artifact so later jobs can reuse `$VERSION`.

---

## What gets built
- **main firmware image**: can be used for OTA-updates etc..., not suitable for initial deployment
- **full firmware image bundle**: .zip with everything needed for initial deployment
    - **main firmware image**
    - **bootloader image**
    - **ota_data_initial image**
    - **partitions image**
    - **manifest.json**: manifest listing all images, their target memory location and some flashing parameters
    - **flash scrip**: script reading the manifest and flashing all images onto the mmodule


---

## Getting builds

### Development builds
**Trigger**: push/merge to `develop` → `publish-dev` uploads **Generic Package** `$osbk-fw-main-dev`.

**Where to download**:
1. Project → **Deploy → Package Registrie** choose an image with the name **`osbk-fw-main-dev`** and the version you want. Versions are derived from git describe.

### Release builds
**Trigger**: Tag a commit on main with a **SemVer** string.
**Add changenotes to the tag message** as they will be added to the release notes automatically.
**Tag on main, not on develop** as the tag pipeline on develop will fail and not restart when merging the tag into main.

Pushing directly to main is no longer possible. A MR has to be used.

**Where to download**:
Project → **Deploy → Releases**: look for **Release `<tag>`**. 

**Release notes** come from the **tag message** (`$CI_COMMIT_TAG_MESSAGE`).

---

## Cleanup dev builds

The pipeline job `cleanup_dev_packages` is executed from a scheduled pipeline and deletes old dev builds. Retention is set by variables set in the pipeline schedule.

---

## Auto MR sync back into develop

In case changes to main need to be made quick and can't flow through develop, a hotfix branch should be used.
To make sure those changes also end up in develop quickly, a MR is generated by the pipeline job `create-mr-main-to-develop`. If there is already a MR, it won't create another one.

As the MR creation needs an API-token, we also need to rotate the token. The pipeline job `rotate_token` is executed by a schedule pipeline and rotates the token and stores it in the ci variable.