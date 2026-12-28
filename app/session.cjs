'use strict';

// A custom data directory has its own Chromium partition. Never borrow the
// regular profile's route, cookies or credentials to make a test look online.
function separateProfile(path, data, normal) {
  return path.relative(normal, data) !== '';
}

function assess(status, sameRoute, previouslyConnected = false) {
  if (!sameRoute || status?.connected !== true) return 'offline';
  if (status.callActive || status.busy) return previouslyConnected ? 'active' : 'offline';
  if (status.draftPresent || status.attachmentsPresent) return 'draft';
  return status.ready === true ? 'ready' : 'offline';
}

module.exports = { separateProfile, assess };
