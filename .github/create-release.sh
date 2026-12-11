set -euo pipefail
IFS=$'\t\n'

gh release view $GITHUB_REF_NAME > /dev/null 2>&1 || gh release create --draft --verify-tag --title $RELEASE_NAME $GITHUB_REF_NAME
