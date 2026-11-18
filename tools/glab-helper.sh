#!/usr/bin/env bash
# Helper script for managing resources in GitLab.
# script by gitlab.com/hhromic

set -Eeuo pipefail

declare -r PROJECT_ID="${PROJECT_ID:-solarus-games/solarus}"
declare -r PACKAGE_NAME="${PACKAGE_NAME:-${PROJECT_ID##*/}}"

declare -r GITLAB_API_V4="https://gitlab.com/api/v4"
declare -r GITLAB_API_PROJECTS="$GITLAB_API_V4/projects"
declare -r GITLAB_API_JOB_ARTIFACTS="$GITLAB_API_PROJECTS/{{pid:url}}/jobs/artifacts"
declare -r GITLAB_API_PACKAGES="$GITLAB_API_PROJECTS/{{pid:url}}/packages"
declare -r GITLAB_API_PIPELINES="$GITLAB_API_PROJECTS/{{pid:url}}/pipelines"
declare -r GITLAB_API_RELEASES="$GITLAB_API_PROJECTS/{{pid:url}}/releases"
declare -r GITLAB_API_REPOSITORY="$GITLAB_API_PROJECTS/{{pid:url}}/repository"
declare -r GITLAB_API_TAGS="$GITLAB_API_PROJECTS/{{pid:url}}/repository/tags"

log() { echo "$@" >&2; }
die() { log "$@"; exit 1; }
show_usage() { cat >&2; exit 1; }

check_req_tools() {
  local _tool
  for _tool in jq curl mktemp unzip; do
    if ! command -v "$_tool" >/dev/null; then
      die "error: missing required tool for this script: $_tool"
    fi
  done
}

# https://github.com/semver/semver/issues/981
is_semver() {
  local -r _d='0|[1-9][0-9]*'  # semver digit
  local -r _pw='[0-9]*[a-zA-Z-][0-9a-zA-Z-]*'  # semver pre-release word
  local -r _mw='[0-9a-zA-Z-]+'  # semver build-metadata word
  [[ "$1" =~ ^($_d)\.($_d)\.($_d)(-(($_d|$_pw)(\.($_d|$_pw))*))?(\+($_mw(\.$_mw)*))?$ ]]
}

in_array() {
  local _element
  for _element in "${@:2}"; do
    [[ $_element == "$1" ]] && return 0
  done
  return 1
}

curl_gitlab() {
  if [[ -z ${GITLAB_TOKEN:-} ]]; then
    die "error: missing required environment variable: GITLAB_TOKEN"
  fi
  curl --silent --fail-with-body --location \
    --variable %GITLAB_TOKEN \
    --expand-header "PRIVATE-TOKEN: {{GITLAB_TOKEN}}" "$@"
}

curl_gitlab_paginate() {
  local _response _retval _page="1"
  while true; do
    _response=$(curl_gitlab "$@" \
                  --url-query page="$_page" \
                  --write-out "\t%header{x-next-page}")
    _retval=$?
    echo "${_response%$'\t'*}"  # body part of the response
    (( _retval != 0 )) && return $_retval
    _page=${_response##*$'\t'}  # x-next-page header value in the response (if any)
    [[ -z $_page ]] && return 0
  done
}

# https://docs.gitlab.com/api/job_artifacts/#download-job-artifacts-by-reference-name
api::jobs::artifacts::download() {
  curl_gitlab --request GET \
    --variable pid="$1" \
    --variable ref_name="$2" \
    --url-query job="$3" \
    --expand-url "$GITLAB_API_JOB_ARTIFACTS/{{ref_name:url}}/download"
}

# https://docs.gitlab.com/api/packages/#list-packages
api::packages::list() {
  curl_gitlab_paginate --request GET \
    --variable pid="$1" \
    --url-query package_name="$2" \
    --url-query package_version="$3" \
    --url-query include_versionless=false \
    --expand-url "$GITLAB_API_PACKAGES"
}

# https://docs.gitlab.com/api/packages/#list-package-files
api::packages::list_package_files() {
  curl_gitlab_paginate --request GET \
    --variable pid="$1" \
    --variable id="$2" \
    --expand-url "$GITLAB_API_PACKAGES/{{id:url}}/package_files"
}

# https://docs.gitlab.com/user/packages/generic_packages/#publish-a-single-file
api::packages::generic::upload_file() {
  curl_gitlab --request PUT \
    --variable pid="$1" \
    --variable name="$2" \
    --variable version="$3" \
    --variable file_name="$4" \
    --upload-file "$5" \
    --expand-url "$GITLAB_API_PACKAGES/generic/{{name:url}}/{{version:url}}/{{file_name:url}}"
}

# https://docs.gitlab.com/api/pipelines/#list-project-pipelines
api::pipelines::list() {
  curl_gitlab_paginate --request GET \
    --variable pid="$1" \
    --url-query ref="$2" \
    --url-query scope="$3" \
    --expand-url "$GITLAB_API_PIPELINES"
}

# https://docs.gitlab.com/api/pipelines/#retrieve-the-latest-pipeline
api::pipelines::get_latest() {
  curl_gitlab --request GET \
    --variable pid="$1" \
    --url-query ref="$2" \
    --expand-url "$GITLAB_API_PIPELINES/latest"
}

# https://docs.gitlab.com/api/pipelines/#delete-a-pipeline
api::pipelines::delete() {
  curl_gitlab --request DELETE \
    --variable pid="$1" \
    --variable id="$2" \
    --expand-url "$GITLAB_API_PIPELINES/{{id:url}}"
}

# https://docs.gitlab.com/api/releases/#create-a-release
api::releases::create() {
  curl_gitlab --request POST \
    --variable pid="$1" \
    --header "Content-Type: application/json" \
    --data-binary @- \
    --expand-url "$GITLAB_API_RELEASES"
}

# https://docs.gitlab.com/api/repositories/#list-all-repository-trees-in-a-project
api::repository::tree() {
  curl_gitlab_paginate --request GET \
    --variable pid="$1" \
    --url-query ref="$2" \
    --expand-url "$GITLAB_API_REPOSITORY/tree"
}

# https://docs.gitlab.com/api/tags/#retrieve-a-single-repository-tag
api::tags::get() {
  curl_gitlab --request GET \
    --variable pid="$1" \
    --variable tag_name="$2" \
    --expand-url "$GITLAB_API_TAGS/{{tag_name:url}}"
}

glab_helper() {
  (( $# < 1 )) && show_usage << __EOF__
Usage: $0 COMMAND [ARGUMENT]...

Available commands:

    job         manage CI/CD pipeline job resources in GitLab
    package     manage package resources in GitLab
    pipeline    manage CI/CD pipeline resources in GitLab
    release     manage release resources in GitLab

__EOF__

  case "$1" in
    job) job "${@:2}" ;;
    package) package "${@:2}" ;;
    pipeline) pipeline "${@:2}" ;;
    release) release "${@:2}" ;;
    *) die "error: unknown command: $1" ;;
  esac
}

job() {
  (( $# < 1 )) && show_usage << __EOF__
Usage: $0 job COMMAND [ARGUMENT]...

Available commands:

    download-artifact    download the job artifact from a CI/CD pipeline job in GitLab

__EOF__

  case "$1" in
    download-artifact) job::download_artifact "${@:2}" ;;
    *) die "error: unknown job command: $1" ;;
  esac
}

job::download_artifact() {
  (( $# < 3 )) && show_usage << __EOF__
Usage: $0 job download-artifact REF_NAME JOB OUTPUT_DIR

Environment variables:

    PROJECT_ID    the project ID or project path to manage (default: $PROJECT_ID)

Important: REF_NAME must be exactly as it appears in GitLab, e.g. "v2.0.0" or "dev".
__EOF__

  local -r _ref_name=$1
  local -r _job=$2
  local -r _output_dir=$3

  local _tmp_dir
  _tmp_dir=$(mktemp -d)
  # shellcheck disable=SC2064
  trap "rm -rf \"$_tmp_dir\"" RETURN EXIT

  local -r _artifact_file=$_tmp_dir/artifact.zip
  if ! api::jobs::artifacts::download "$PROJECT_ID" "$_ref_name" "$_job" > "$_artifact_file"; then
    jq -c < "$_artifact_file" && return 1
  fi
  unzip -d "$_output_dir" "$_artifact_file"
}

package() {
  (( $# < 1 )) && show_usage << __EOF__
Usage: $0 package COMMAND [ARGUMENT]...

Available commands:

    upload           upload files for a generic package in GitLab
    gen-links        generate release assets links for a generic package in GitLab
    gen-checksums    generate file checksums for a generic package in GitLab

__EOF__

  case "$1" in
    upload) package::upload "${@:2}" ;;
    gen-links) package::gen_links "${@:2}" ;;
    gen-checksums) package::gen_checksums "${@:2}" ;;
    *) die "error: unknown package command: $1" ;;
  esac
}

package::upload() {
  (( $# < 2 )) && show_usage << __EOF__
Usage: $0 package upload VERSION FILE [FILE]...

Environment variables:

    PROJECT_ID      the project ID or project path to manage (default: $PROJECT_ID)
    PACKAGE_NAME    the generic package name to manage (default: $PACKAGE_NAME)

Important: VERSION must be in the form MAJOR.MINOR.PATCH (without any "v" prefix).
__EOF__

  local -r _version=$1
  if ! is_semver "$_version"; then
    die "error: version argument is not in valid semver format: $_version"
  fi

  local _file
  for _file in "${@:2}"; do
    log "uploading file for generic package $PACKAGE_NAME/$_version: $_file"
    api::packages::generic::upload_file \
      "$PROJECT_ID" "$PACKAGE_NAME" "$_version" "${_file##*/}" "$_file" | jq -c
  done
}

package::gen_links() {
  (( $# < 1 )) && show_usage << __EOF__
Usage: $0 package gen-links VERSION

Environment variables:

    PROJECT_ID      the project ID or project path to manage (default: $PROJECT_ID)
    PACKAGE_NAME    the generic package name to manage (default: $PACKAGE_NAME)

Important: VERSION must be in the form MAJOR.MINOR.PATCH (without any "v" prefix).
__EOF__

  local -r _version=$1
  if ! is_semver "$_version"; then
    die "error: version argument is not in valid semver format: $_version"
  fi

  local _response _id
  if ! _response=$(api::packages::list "$PROJECT_ID" "$PACKAGE_NAME" "$_version"); then
    jq -c <<< "$_response" && return 1
  fi
  _id=$(jq -r '.[].id' <<< "$_response")
  if [[ -z $_id ]]; then
    die "error: package $PACKAGE_NAME/$_version not found"
  fi

  # https://docs.gitlab.com/user/packages/generic_packages/#download-a-single-file
  local -r _url="$GITLAB_API_PACKAGES/generic/{{name:url}}/{{version:url}}/{{file_name:url}}"

  api::packages::list_package_files "$PROJECT_ID" "$_id" \
    | jq -c --arg url "$_url" \
        --arg pid "$PROJECT_ID" --arg name "$PACKAGE_NAME" --arg version "$_version" \
        'map(.file_name as $file_name
             | {name:$file_name,
                url:($url | gsub("{{pid:url}}"; $pid | @uri)
                          | gsub("{{name:url}}"; $name | @uri)
                          | gsub("{{version:url}}"; $version | @uri)
                          | gsub("{{file_name:url}}"; $file_name | @uri)),
                link_type:"package"})'
}

package::gen_checksums() {
  (( $# < 1 )) && show_usage << __EOF__
Usage: $0 package gen-checksums VERSION

Environment variables:

    PROJECT_ID      the project ID or project path to manage (default: $PROJECT_ID)
    PACKAGE_NAME    the generic package name to manage (default: $PACKAGE_NAME)

Important: VERSION must be in the form MAJOR.MINOR.PATCH (without any "v" prefix).
__EOF__

  local -r _version=$1
  if ! is_semver "$_version"; then
    die "error: version argument is not in valid semver format: $_version"
  fi

  local _response _id
  if ! _response=$(api::packages::list "$PROJECT_ID" "$PACKAGE_NAME" "$_version"); then
    jq -c <<< "$_response" && return 1
  fi
  _id=$(jq -r '.[].id' <<< "$_response")
  if [[ -z $_id ]]; then
    die "error: package $PACKAGE_NAME/$_version not found"
  fi

  api::packages::list_package_files "$PROJECT_ID" "$_id" \
    | jq -r '.[] | "\(.file_sha256)  \(.file_name)"'
}

pipeline() {
  (( $# < 1 )) && show_usage << __EOF__
Usage: $0 pipeline COMMAND [ARGUMENT]...

Available commands:

    clean    delete non-latest CI/CD pipelines for a ref in GitLab
    prune    delete CI/CD pipelines for non-existing refs in GitLab
    purge    delete all CI/CD pipelines for a ref in GitLab

__EOF__

  case "$1" in
    clean) pipeline::clean "${@:2}" ;;
    prune) pipeline::prune "${@:2}" ;;
    purge) pipeline::purge "${@:2}" ;;
    *) die "error: unknown pipeline command: $1" ;;
  esac
}

pipeline::clean() {
  (( $# < 1 )) && show_usage << __EOF__
Usage: $0 pipeline clean REF_NAME

Environment variables:

    PROJECT_ID    the project ID or project path to manage (default: $PROJECT_ID)

Important: REF_NAME must be exactly as it appears in GitLab, e.g. "v2.0.0" or "dev".
__EOF__

  local -r _ref_name=$1

  local _response _latest_id
  if ! _response=$(api::pipelines::get_latest "$PROJECT_ID" "$_ref_name"); then
    jq -c <<< "$_response" && return 1
  fi
  _latest_id=$(jq -r '.id' <<< "$_response")

  log "latest CI/CD pipeline ID for ref '$_ref_name': $_latest_id"
  pipeline::purge "$_ref_name" "$_latest_id"
}

pipeline::prune() {
  local _response
  if ! _response=$(api::pipelines::list "$PROJECT_ID" "" finished); then
    jq -c <<< "$_response" && return 1
  fi

  local -a _existing=()
  local _id _ref _found _total=0
  while IFS=$'\t' read -r _id _ref; do
    _found=0
    if ! in_array "$_ref" "${_existing[@]}"; then
      if api::repository::tree "$PROJECT_ID" "$_ref" >/dev/null; then
        _existing+=("$_ref")
        _found=1
      fi
    else
      _found=1
    fi
    if (( _found )); then
      log "skipping CI/CD pipeline ID '$_id' for existing ref '$_ref'"
      continue
    fi
    if ! _response=$(api::pipelines::delete "$PROJECT_ID" "$_id"); then
      jq -c <<< "$_response" && return 1
    fi
    log "deleted CI/CD pipeline ID '$_id' for non-existing ref '$_ref'"
    (( _total++ ))
  done < <(jq -r '.[] | [.id, .ref] | @tsv' <<< "$_response")
  log "deleted $_total CI/CD pipeline(s) for non-existing refs"
}

pipeline::purge() {
  (( $# < 1 )) && show_usage << __EOF__
Usage: $0 pipeline purge REF_NAME [EXCLUDE_ID]...

Environment variables:

    PROJECT_ID    the project ID or project path to manage (default: $PROJECT_ID)

Important: REF_NAME must be exactly as it appears in GitLab, e.g. "v2.0.0" or "dev".
__EOF__

  local -r _ref_name=$1

  local _id _total=0
  if ! _response=$(api::pipelines::list "$PROJECT_ID" "$_ref_name" finished); then
    jq -c <<< "$_response" && return 1
  fi
  for _id in $(jq -r '.[].id' <<< "$_response"); do
    (( $# > 1 )) && in_array "$_id" "${@:2}" && continue
    if ! _response=$(api::pipelines::delete "$PROJECT_ID" "$_id"); then
      jq -c <<< "$_response" && return 1
    fi
    log "deleted CI/CD pipeline ID '$_id' for ref '$_ref_name'"
    (( _total++ ))
  done
  log "deleted $_total CI/CD pipeline(s) for ref '$_ref_name'"
}

release() {
  (( $# < 1 )) && show_usage << __EOF__
Usage: $0 release COMMAND [ARGUMENT]...

Available commands:

    create    create a new release in GitLab

__EOF__

  case "$1" in
    create) release::create "${@:2}" ;;
    *) die "error: unknown release command: $1" ;;
  esac
}

release::create() {
  (( $# < 2 )) && show_usage << __EOF__
Usage: $0 release create VERSION NOTES_FILE [RELEASED_AT]

Environment variables:

    PROJECT_ID      the project ID or project path to manage (default: $PROJECT_ID)
    PACKAGE_NAME    the generic package name to manage (default: $PACKAGE_NAME)

Important: VERSION must be in the form MAJOR.MINOR.PATCH (without any "v" prefix).
__EOF__

  local -r _version=$1
  local -r _notes_file=$2
  local -r _released_at=${3:-}
  local -r _tag_name=v$_version
  if ! is_semver "$_version"; then
    die "error: version argument is not in valid semver format: $_version"
  fi
  if ! api::tags::get "$PROJECT_ID" "$_tag_name" >/dev/null; then
    die "error: tag not found in repository: $_tag_name"
  fi

  local _notes _links _body _response
  _notes=$(<"$_notes_file")$'\n' || return
  _links=$(package::gen_links "$_version") || return
  _body=$(jq -cn \
    --arg tag_name "$_tag_name" --arg description "$_notes" --arg released_at "$_released_at" \
    --argjson links "$_links" \
    '{tag_name:$tag_name,description:$description,assets:{links:$links},
      released_at:($released_at | if . != "" then . else null end)}')
  if ! _response=$(api::releases::create "$PROJECT_ID" <<< "$_body"); then
    jq -c <<< "$_response" && return 1
  fi
  jq -r '"release created: \(.name) (\(.commit.id))"' <<< "$_response"
}

check_req_tools
glab_helper "$@" || exit
