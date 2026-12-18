# Deletes old Generic packages named `${APP_NAME}-dev`

import os, sys, datetime, typing
import gitlab

def env(name, default = None):
    v = os.environ.get(name, default)
    if v is None:
        print(f"Missing env: {name}", file=sys.stderr)
        sys.exit(2)
    return v

URL = env("CI_SERVER_URL")
PROJECT_ID = int(env("CI_PROJECT_ID"))
PACKAGE_NAME = (env("APP_NAME") + "-dev")
DAYS = int(env("CLEANUP_KEEP_DAYS"))
KEEP_LAST = int(env("CLEANUP_KEEP_LAST", "0"))
DRY_RUN = env("DRY_RUN", "0") == "1"

job_token = os.environ.get("CI_JOB_TOKEN")

gl = gitlab.Gitlab(URL, job_token=job_token)

project = gl.projects.get(PROJECT_ID)

# Pull the full list before deleting to avoid pagination+mutation problems
packages = project.packages.list(
    package_type="generic",
    package_name=PACKAGE_NAME,
    order_by="created_at",
    sort="asc",
    per_page=100,
    get_all=True,
)

if not packages:
    print(f"No packages found for name={PACKAGE_NAME}")
    sys.exit(0)

now = datetime.datetime.now(datetime.timezone.utc)
threshold = now - datetime.timedelta(days=DAYS)

candidates = []
for p in packages:
    created = datetime.datetime.fromisoformat(p.created_at.replace("Z", "+00:00"))
    if created < threshold:
        candidates.append((created, p))

candidates.sort(key=lambda t: t[0], reverse=True)
to_delete = candidates[KEEP_LAST:] if KEEP_LAST > 0 else candidates

print(f"Found {len(packages)} total '{PACKAGE_NAME}' packages; "
      f"{len(candidates)} older than {DAYS}d; deleting {len(to_delete)} (KEEP_LAST={KEEP_LAST}).")

errors = 0
for created, pkg in to_delete:
    msg = f"- {pkg.name}@{pkg.version} (id={pkg.id}, created={pkg.created_at})"
    if DRY_RUN:
        print(f"DRY-RUN would delete {msg}")
        continue
    try:
        pkg.delete()  # DELETE /projects/:id/packages/:package_id
        print(f"Deleted {msg}")
    except gitlab.GitlabError as e:
        errors += 1
        print(f"FAILED to delete {msg}: {e}", file=sys.stderr)

if errors:
    sys.exit(1)
