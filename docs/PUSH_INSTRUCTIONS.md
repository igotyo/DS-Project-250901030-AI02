# Publish the graded Git history

The ZIP contains a source snapshot and a sibling `DS-Project-250901030-AI02.bundle`.
The bundle is a real Git archive containing all local branches, unsquashed
commits and the annotated release tag. Do not upload individual source files
via GitHub's web upload tool; that would lose the incremental history.

1. Extract the ZIP, open Git Bash/PowerShell in the extracted folder (the
   directory containing the .bundle file), and run these commands:

```sh
git clone --branch main DS-Project-250901030-AI02.bundle DS-Project-250901030-AI02-git
cd DS-Project-250901030-AI02-git
git branch feat/linked-list origin/feat/linked-list
git branch feat/hash-table origin/feat/hash-table
git branch feat/min-heap origin/feat/min-heap
git branch benchmark-suite origin/benchmark-suite
git remote set-url origin https://github.com/igotyo/DS-Project-250901030-AI02.git
git log --oneline --graph --all
git branch
git tag
git push -u origin --all
git push origin --tags
```

2. Authenticate as the repository owner or a collaborator with write access
   when Git Credential Manager asks. Never share credentials in the chat.
3. Open https://github.com/igotyo/DS-Project-250901030-AI02 and verify main,
   the four feature branches, the commit history and tag v1.0-final.
4. If the remote is no longer empty and push reports a non-fast-forward error,
   do not force push. Inspect/reconcile the remote history first.

The source snapshot is ready to build without Git; use the bundle for submission.
