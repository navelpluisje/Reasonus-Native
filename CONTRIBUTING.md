# Contributing

When contributing to this repository, please first discuss the change you wish to make via issue,
or the Reaper forum before making a change.

## Code of Conduct

Please note there is
a [Code of Conduct](https://github.com/navelpluisje/Reasonus-Native/blob/development/CODE_OF_CONDUCT.md), please
follow it in all your interactions with the project.

## Use of AI

Use of AI is discoraged for the following reasons:

- Writing you own code is more satisfying, and you'll learn more by doing it yourself. If you run into issues during
  developing, reach out via the issue you're trying to fix. I'm happy to try to help you further.
- Environmental reasons. AI is extremely power hungry and therefor not beneficial to a better climate. Currently, a
  single Microsoft datacenter in the Netherlands is consuming over 1% of the countries power usage (and there are more
  data centers than 1).
- Ethical reasons. A lot of the LLM's are fed with data, code, music, art, literature etc., where they did not pay for.
  Also, no one knows how the data has been processed and if it is biased yes or no. We all know the big tech companies
  were willing to support Trump financially, so beside stealing they also support a leader with autocratic and fascist
  tendencies.
- The upcoming move from GitHub to Codeberg (not in the short term as there are some technical difficulties).

Of course it's up to you if you want to use AI yes or no, but I might decline pull requests for this reason.

## Filing an Issue or requesting a feature

1. Look for a similar issue or feature request that may already exist.
2. If none exists, create a new issue or feature request and provide as much description and context as possible.
3. Apply any relevant labels to the issue (operating system, device etc.).

## Pull Request Process

1. Find the issue you want to work on. If no relevant issue exists, see above and file an issue, then continue to the
   next step.
2. Add the `working on it` label to the issue and add a comment you've started working on it.
3. Create a branch in your local fork with at least the issue number in the name.
4. Implement the code changes described by the issue.
5. When all your changes are complete to your satisfaction, commit all your changes and follow
   the [Git Commit Guidelines](#git-commit-guidelines)

## Updating an existing fork

1. Go to your cloned directory and add the main repository as your upstream

       git remote add upstream  https://github.com/mozilla/experimenter

2. Fetch the latest changes from the main repository

       git fetch upstream

3. Merge the changes from the main repository into your forked branch

       git merge upstream/main

---

- 09-12-2026: first setup 