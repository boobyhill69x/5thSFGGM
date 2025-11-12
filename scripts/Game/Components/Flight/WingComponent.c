// WingComponent.c
// Configurable wing component with multiple sections

enum WingSide
{
	LEFT,
	RIGHT,
	CENTER
}

enum WingType
{
	MAIN_WING,
	CANARD,
	HORIZONTAL_STABILIZER,
	VERTICAL_STABILIZER,
	DELTA_WING
}

//------------------------------------------------------------------------------------------------
// Wing section configuration
class WingSection
{
	[Attribute("5.0", UIWidgets.EditBox, "Section span in meters")]
	float m_fSpan;

	[Attribute("2.0", UIWidgets.EditBox, "Root chord in meters")]
	float m_fRootChord;

	[Attribute("1.0", UIWidgets.EditBox, "Tip chord in meters")]
	float m_fTipChord;

	[Attribute("0.5", UIWidgets.EditBox, "Lift coefficient multiplier")]
	float m_fLiftMultiplier;

	[Attribute("0.3", UIWidgets.EditBox, "Drag coefficient multiplier")]
	float m_fDragMultiplier;

	[Attribute("15", UIWidgets.EditBox, "Stall angle in degrees")]
	float m_fStallAngle;

	[Attribute("0 0 0", UIWidgets.EditBox, "Position relative to wing root")]
	vector m_vPosition;

	[Attribute("0", UIWidgets.EditBox, "Dihedral angle in degrees")]
	float m_fDihedral;

	[Attribute("0", UIWidgets.EditBox, "Sweep angle in degrees")]
	float m_fSweep;

	[Attribute("0", UIWidgets.EditBox, "Twist (washout) angle in degrees")]
	float m_fTwist;

	//------------------------------------------------------------------------------------------------
	float GetArea()
	{
		// Trapezoidal wing section area
		return 0.5 * (m_fRootChord + m_fTipChord) * m_fSpan;
	}

	//------------------------------------------------------------------------------------------------
	float GetAspectRatio()
	{
		float area = GetArea();
		if (area > 0)
			return (m_fSpan * m_fSpan) / area;
		return 1.0;
	}

	//------------------------------------------------------------------------------------------------
	float GetMeanChord()
	{
		return (m_fRootChord + m_fTipChord) * 0.5;
	}
}

//------------------------------------------------------------------------------------------------
// Main wing component
class WingComponent : ScriptComponent
{
	[Attribute("0", UIWidgets.ComboBox, "Wing side", "", ParamEnumArray.FromEnum(WingSide))]
	protected WingSide m_eSide;

	[Attribute("0", UIWidgets.ComboBox, "Wing type", "", ParamEnumArray.FromEnum(WingType))]
	protected WingType m_eType;

	[Attribute("20.0", UIWidgets.EditBox, "Total wing area in m²")]
	protected float m_fTotalArea;

	[Attribute("8.0", UIWidgets.EditBox, "Wing aspect ratio")]
	protected float m_fAspectRatio;

	[Attribute("0.05", UIWidgets.EditBox, "Oswald efficiency factor")]
	protected float m_fOswaldEfficiency;

	[Attribute("5.5", UIWidgets.EditBox, "Lift curve slope (per radian)")]
	protected float m_fLiftCurveSlope;

	[Attribute("0", UIWidgets.EditBox, "Zero-lift angle of attack (degrees)")]
	protected float m_fZeroLiftAoA;

	// Wing sections (root, mid, tip)
	protected ref array<ref WingSection> m_aSections;

	// Calculated values
	protected float m_fCurrentLift;
	protected float m_fCurrentDrag;
	protected vector m_vLiftForce;
	protected vector m_vDragForce;

	//------------------------------------------------------------------------------------------------
	void WingComponent(IEntityComponentSource src, IEntity ent, IEntity parent)
	{
		m_aSections = new array<ref WingSection>;

		// Create default sections
		CreateDefaultSections();

		m_fCurrentLift = 0;
		m_fCurrentDrag = 0;
		m_vLiftForce = vector.Zero;
		m_vDragForce = vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	void CreateDefaultSections()
	{
		// Root section
		WingSection root = new WingSection();
		root.m_fSpan = 3.0;
		root.m_fRootChord = 3.0;
		root.m_fTipChord = 2.5;
		root.m_fLiftMultiplier = 1.0;
		root.m_fDragMultiplier = 1.0;
		root.m_fStallAngle = 15;
		root.m_vPosition = Vector(0, 0, 0);
		root.m_fDihedral = 0;
		root.m_fSweep = 0;
		root.m_fTwist = 0;
		m_aSections.Insert(root);

		// Mid section
		WingSection mid = new WingSection();
		mid.m_fSpan = 3.0;
		mid.m_fRootChord = 2.5;
		mid.m_fTipChord = 2.0;
		mid.m_fLiftMultiplier = 0.95;
		mid.m_fDragMultiplier = 1.05;
		mid.m_fStallAngle = 14;
		mid.m_vPosition = Vector(0, 0, 3.0);
		mid.m_fDihedral = 2;
		mid.m_fSweep = 0;
		mid.m_fTwist = -1;
		m_aSections.Insert(mid);

		// Tip section
		WingSection tip = new WingSection();
		tip.m_fSpan = 2.0;
		tip.m_fRootChord = 2.0;
		tip.m_fTipChord = 1.0;
		tip.m_fLiftMultiplier = 0.85;
		tip.m_fDragMultiplier = 1.15;
		tip.m_fStallAngle = 12;
		tip.m_vPosition = Vector(0, 0, 6.0);
		tip.m_fDihedral = 4;
		tip.m_fSweep = 0;
		tip.m_fTwist = -2;
		m_aSections.Insert(tip);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		// Calculate total wing area from sections if needed
		RecalculateTotalArea();
	}

	//------------------------------------------------------------------------------------------------
	void RecalculateTotalArea()
	{
		float totalArea = 0;
		foreach (WingSection section : m_aSections)
		{
			if (section)
				totalArea += section.GetArea();
		}

		if (totalArea > 0)
			m_fTotalArea = totalArea;
	}

	//------------------------------------------------------------------------------------------------
	void CalculateForces(float airspeed, float aoa, float dynamicPressure, out vector liftForce, out vector dragForce)
	{
		liftForce = vector.Zero;
		dragForce = vector.Zero;

		if (airspeed < 0.1)
			return;

		// Calculate forces for each section
		foreach (WingSection section : m_aSections)
		{
			if (!section)
				continue;

			// Effective angle of attack for this section (including twist)
			float effectiveAoA = aoa + section.m_fTwist;

			// Calculate lift coefficient for this section
			float sectionLiftCoeff = CalculateSectionLiftCoefficient(effectiveAoA, section);

			// Calculate drag coefficient
			float sectionDragCoeff = CalculateSectionDragCoefficient(sectionLiftCoeff, section);

			// Calculate forces for this section
			float sectionArea = section.GetArea();

			float sectionLift = dynamicPressure * sectionArea * sectionLiftCoeff * section.m_fLiftMultiplier;
			float sectionDrag = dynamicPressure * sectionArea * sectionDragCoeff * section.m_fDragMultiplier;

			// Account for dihedral effect
			float dihedralRad = section.m_fDihedral * Math.DEG2RAD;
			float dihedralFactor = Math.Cos(dihedralRad);

			// Add to total forces
			m_fCurrentLift += sectionLift * dihedralFactor;
			m_fCurrentDrag += sectionDrag;
		}

		// Convert to force vectors (simplified)
		// In actual implementation, these would be transformed by aircraft orientation
		liftForce = Vector(0, m_fCurrentLift, 0);
		dragForce = Vector(0, 0, -m_fCurrentDrag);

		m_vLiftForce = liftForce;
		m_vDragForce = dragForce;
	}

	//------------------------------------------------------------------------------------------------
	float CalculateSectionLiftCoefficient(float aoa, WingSection section)
	{
		// Adjust for zero-lift angle
		float effectiveAoA = aoa - m_fZeroLiftAoA;
		float aoaRad = effectiveAoA * Math.DEG2RAD;

		// Check for stall
		if (Math.AbsFloat(effectiveAoA) < section.m_fStallAngle)
		{
			// Linear region: CL = CL_alpha * alpha
			return m_fLiftCurveSlope * aoaRad;
		}
		else
		{
			// Post-stall region
			float stallRad = section.m_fStallAngle * Math.DEG2RAD;
			float maxCL = m_fLiftCurveSlope * stallRad;

			// Exponential decay after stall
			float excessAngle = Math.AbsFloat(effectiveAoA) - section.m_fStallAngle;
			float stalledLift = maxCL * Math.Exp(-excessAngle / 8.0);

			return Math.Clamp(stalledLift, 0, maxCL) * (effectiveAoA > 0 ? 1 : -1);
		}
	}

	//------------------------------------------------------------------------------------------------
	float CalculateSectionDragCoefficient(float liftCoeff, WingSection section)
	{
		// Parasitic drag
		float cd0 = 0.02; // Base drag coefficient

		// Induced drag: CDi = CL² / (π * e * AR)
		float aspectRatio = section.GetAspectRatio();
		float inducedDrag = (liftCoeff * liftCoeff) / (Math.PI * m_fOswaldEfficiency * aspectRatio);

		// Total drag
		return cd0 + inducedDrag;
	}

	//------------------------------------------------------------------------------------------------
	// Wing section management
	void AddSection(WingSection section)
	{
		if (section)
		{
			m_aSections.Insert(section);
			RecalculateTotalArea();
		}
	}

	//------------------------------------------------------------------------------------------------
	void RemoveSection(int index)
	{
		if (index >= 0 && index < m_aSections.Count())
		{
			m_aSections.Remove(index);
			RecalculateTotalArea();
		}
	}

	//------------------------------------------------------------------------------------------------
	void ClearSections()
	{
		m_aSections.Clear();
		m_fTotalArea = 0;
	}

	//------------------------------------------------------------------------------------------------
	WingSection GetSection(int index)
	{
		if (index >= 0 && index < m_aSections.Count())
			return m_aSections[index];
		return null;
	}

	//------------------------------------------------------------------------------------------------
	int GetSectionCount()
	{
		return m_aSections.Count();
	}

	//------------------------------------------------------------------------------------------------
	// Getters
	float GetTotalArea() { return m_fTotalArea; }
	float GetAspectRatio() { return m_fAspectRatio; }
	WingSide GetSide() { return m_eSide; }
	WingType GetWingType() { return m_eType; }
	float GetCurrentLift() { return m_fCurrentLift; }
	float GetCurrentDrag() { return m_fCurrentDrag; }
	vector GetLiftForce() { return m_vLiftForce; }
	vector GetDragForce() { return m_vDragForce; }

	//------------------------------------------------------------------------------------------------
	// Setters
	void SetLiftCurveSlope(float slope) { m_fLiftCurveSlope = slope; }
	void SetOswaldEfficiency(float efficiency) { m_fOswaldEfficiency = Math.Clamp(efficiency, 0, 1); }
	void SetZeroLiftAoA(float angle) { m_fZeroLiftAoA = angle; }

	//------------------------------------------------------------------------------------------------
	// Configuration helpers
	void ConfigureAsMainWing()
	{
		m_eType = WingType.MAIN_WING;
		m_fLiftCurveSlope = 5.5;
		m_fOswaldEfficiency = 0.8;
		m_fZeroLiftAoA = 0;
	}

	//------------------------------------------------------------------------------------------------
	void ConfigureAsCanard()
	{
		m_eType = WingType.CANARD;
		m_fLiftCurveSlope = 4.5;
		m_fOswaldEfficiency = 0.7;
		m_fZeroLiftAoA = 2;
	}

	//------------------------------------------------------------------------------------------------
	void ConfigureAsDeltaWing()
	{
		m_eType = WingType.DELTA_WING;
		m_fLiftCurveSlope = 4.0;
		m_fOswaldEfficiency = 0.6;
		m_fZeroLiftAoA = 0;

		// Delta wings typically have different characteristics
		ClearSections();

		// Single large section for delta configuration
		WingSection delta = new WingSection();
		delta.m_fSpan = 8.0;
		delta.m_fRootChord = 6.0;
		delta.m_fTipChord = 1.0;
		delta.m_fLiftMultiplier = 1.0;
		delta.m_fDragMultiplier = 1.2;
		delta.m_fStallAngle = 20; // Delta wings have higher stall angles
		delta.m_vPosition = Vector(0, 0, 0);
		delta.m_fDihedral = 0;
		delta.m_fSweep = 45; // High sweep angle
		delta.m_fTwist = 0;

		m_aSections.Insert(delta);
		RecalculateTotalArea();
	}
}
