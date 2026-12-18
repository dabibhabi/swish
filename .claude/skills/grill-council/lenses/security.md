# Lens: security

Check: trust boundaries (who controls each input); authentication and authorisation per operation; input validation at every boundary; secrets storage and rotation; attack surface added by the change; failure behaviour (fail closed?); logging of sensitive data.
Evidence: the boundary, the untrusted input, and the path:line where it is or is not checked.
Traps: security goals with no threat model; trusting data from another internal service by default; secrets in config or logs.
