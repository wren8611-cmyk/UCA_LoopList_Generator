#pragma once

#include <vector>

#include "General/HadronCatalog.hxx"
#include "General/TwoHadron.hxx"

namespace General {

// A row is { sink pair, source pair } or { sink pair, source pair, directory name }.
// Without the third entry, the directory name is built from the 5-character abbreviations.
inline const std::vector<Channel> channels = {
    // sink                       source                      directory name read by hadron_force
    { { Proton,   DM        }, { Proton,   DM        }, "ProtDM____ProtDM"    },
    { { Neutron,  Dbar0     }, { Proton,   DM        }, "NeutDbarZ____ProtDM" },
    { { Proton,   DstarM        }, { Proton,   DstarM        }},
    { { Neutron,  Dstarbar0     }, { Proton,   DstarM        }},
    { { Proton,   DM        }, { Proton,   DstarM        }},
    { { Neutron,  Dbar0     }, { Proton,   DstarM        }},
    { { Proton,   DstarM        }, { Proton,   DM        }},
    { { Neutron,  Dstarbar0     }, { Proton,   DM        }},
    { { rho,      rho       }, { rho,      rho       }, "JpsiJpsi_JpsiJpsi"   },
    { { Jpsi,     pi        }, { Jpsi,     pi        } },
    { { Proton,   Proton    }, { Proton,   Proton    } },
    { { Proton,   Neutron   }, { Proton,   Neutron   } },
    { { LambdaC,  Dbar0     }, { LambdaC,  Dbar0     } },
    { { LambdaC,  Dbar0     }, { SigmaCPP, DM        } },
    { { SigmaCPP, DM        }, { LambdaC,  Dbar0     } },
    { { SigmaCPP, DM        }, { SigmaCPP, DM        } },
    { { SigmaCPP, Dbar0     }, { SigmaCPP, Dbar0     } },
    { { LambdaC,  Dstarbar0 }, { LambdaC,  Dstarbar0 } },
    { { LambdaC,  Dstarbar0 }, { SigmaCPP, DstarM    } },
    { { SigmaCPP, DstarM    }, { LambdaC,  Dstarbar0 } },
    { { SigmaCPP, DstarM    }, { SigmaCPP, DstarM    } },
    { { SigmaCPP, Dstarbar0 }, { SigmaCPP, Dstarbar0 } },
};

}  // namespace General
