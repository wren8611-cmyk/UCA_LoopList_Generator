#pragma once

#include <vector>

#include "General/HadronCatalog.hxx"
#include "General/TwoHadron.hxx"

namespace General {

// A row is { sink pair, source pair } or { sink pair, source pair, directory name }.
// Without the third entry, the directory name is built from the 5-character abbreviations.
inline const std::vector<Channel> channels = {
    // sink                       source                      directory name read by hadron_force
    { { Proton,   DM        }, { Proton,   DM        }, "ProtDM____ProtDM___"    },
    { { Neutron,  Dbar0     }, { Proton,   DM        }, "NeutDbarZ____ProtDM" },
    { { Proton,   DstarM        }, { Proton,   DstarM        }, "ProtDstarM____ProtDstarM___"},
    { { Neutron,  Dstarbar0     }, { Proton,   DstarM        }, "NeutDstarbarZ____ProtDstarM"},
    { { Proton,   DM        }, { Proton,   DstarM        }},
    { { Neutron,  Dbar0     }, { Proton,   DstarM        }},
    { { Proton,   DstarM        }, { Proton,   DM        }},
    { { Neutron,  Dstarbar0     }, { Proton,   DM        }},
    { { rho,      rho       }, { rho,      rho       }, "JpsiJpsi_JpsiJpsi"   },
    { { Jpsi,     pi        }, { Jpsi,     pi        }, "Jpsipi____Jpsipi_"   },
    { { Proton,   Proton    }, { Proton,   Proton    } },
    { { Proton,   Neutron   }, { Proton,   Neutron   } },
    { { LambdaC,  Dbar0     }, { LambdaC,  Dbar0     } }, // for Pc
    { { LambdaC,  Dbar0     }, { LambdaC,  Dstarbar0 } },
    { { LambdaC,  Dstarbar0 }, { LambdaC,  Dbar0     } },
    { { LambdaC,  Dstarbar0 }, { LambdaC,  Dstarbar0 } },
    { { LambdaC,  Dbar0     }, { SigmaCPP, DM        } },
    { { LambdaC,  Dbar0     }, { SigmaCPP, DstarM    } },
    { { LambdaC,  Dstarbar0 }, { SigmaCPP, DM        } },
    { { LambdaC,  Dstarbar0 }, { SigmaCPP, DstarM    } },
    { { SigmaCPP, DM        }, { LambdaC,  Dbar0     } },
    { { SigmaCPP, DM        }, { LambdaC,  Dstarbar0 } },
    { { SigmaCPP, DstarM    }, { LambdaC,  Dbar0     } },
    { { SigmaCPP, DstarM    }, { LambdaC,  Dstarbar0 } },
    { { SigmaCPP, DM        }, { SigmaCPP, DM        } },
    { { SigmaCPP, DM        }, { SigmaCPP, DstarM    } },
    { { SigmaCPP, DstarM    }, { SigmaCPP, DM        } },
    { { SigmaCPP, DstarM    }, { SigmaCPP, DstarM    } },
    { { SigmaCPP, Dbar0     }, { SigmaCPP, Dbar0     } },
    { { SigmaCPP, Dbar0     }, { SigmaCPP, Dstarbar0 } },
    { { SigmaCPP, Dstarbar0 }, { SigmaCPP, Dbar0     } },
    { { SigmaCPP, Dstarbar0 }, { SigmaCPP, Dstarbar0 } },
    { { Proton,   EtaC      }, { Proton,   EtaC      } },
    { { Proton,   EtaC      }, { Proton,   Jpsi      } },
    { { Proton,   Jpsi      }, { Proton,   EtaC      } },
    { { Proton,   Jpsi      }, { Proton,   Jpsi      } },
    { { Proton,   EtaC      }, { LambdaC,  Dbar0     } },
    { { Proton,   EtaC      }, { LambdaC,  Dstarbar0 } },
    { { Proton,   Jpsi      }, { LambdaC,  Dbar0     } },
    { { Proton,   Jpsi      }, { LambdaC,  Dstarbar0 } },
    { { Proton,   EtaC      }, { SigmaCPP, DM        } },
    { { Proton,   EtaC      }, { SigmaCPP, DstarM    } },
    { { Proton,   Jpsi      }, { SigmaCPP, DM        } },
    { { Proton,   Jpsi      }, { SigmaCPP, DstarM    } },
    { { LambdaC,  Dbar0     }, { Proton,   EtaC      } },
    { { LambdaC,  Dbar0     }, { Proton,   Jpsi      } },
    { { LambdaC,  Dstarbar0 }, { Proton,   EtaC      } },
    { { LambdaC,  Dstarbar0 }, { Proton,   Jpsi      } },
    { { SigmaCPP, DM        }, { Proton,   EtaC      } },
    { { SigmaCPP, DM        }, { Proton,   Jpsi      } },
    { { SigmaCPP, DstarM    }, { Proton,   EtaC      } },
    { { SigmaCPP, DstarM    }, { Proton,   Jpsi      } },
    { { SigmaCSPP, DstarM    }, { SigmaCSPP, DstarM    } },
    { { SigmaCSPP, Dstarbar0 }, { SigmaCSPP, Dstarbar0 } }, // end for Pc
    // bottom; the other bottom channels of hadron_force read the list of a row in this table,
    // except Bstar B and Bstar Bstar with isospin 0, which Channel cannot express.
    { { Proton,   EtaB      }, { Proton,   EtaB      }, "ProtEtaC_ProtEtaC"   },
    { { Proton,   Upsilon   }, { Proton,   Upsilon   }, "ProtJpsi_ProtJpsi"   },
    { { EtaB,     EtaB      }, { EtaB,     EtaB      }, "EtaC_____EtaC____"   },
    { { BstarP,   BP        }, { BstarP,   BP        }, "Dsstar____Ds___"     },
};

}  // namespace General
