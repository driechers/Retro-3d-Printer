# TODO Create WAV files using py-kcs
# Cap files at 30 min and split between sides and tapes
# Basic packetization protocol
#   SOH // Mitigate start of tape noise, and REM resume noise
#   SOH // Expect we have noise in buffer from first so flush out a few bytes
#   SOH
#   STX // Indicates 4k Meat Pack Frame
#   Meat Pack

#   SOH
#   SOH
#   SOH
#   EOT # Indicates stop tape. ie flip or eject
#   Null Terminated string (Printed to screen)
#   Extra nulls for good measure
